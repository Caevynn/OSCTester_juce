#pragma once

#include <string>
#include <vector>
#include <variant>
#include <functional>
#include <map>
#include <optional>
#include <cassert>

namespace OSC
{
    template<typename T>
    concept IsUnsignedOptional = requires
    {
        typename T::value_type;
        std::same_as<T, std::optional<typename T::value_type>>;
        requires std::is_unsigned_v<typename T::value_type>;
    };

    template<typename T>
    concept IsSupported =
        IsUnsignedOptional<T> ||
        std::is_arithmetic_v<T> ||
        std::is_same_v<T, std::string>;

    struct AnyValue {};

    struct CanConvertInt
    {
        template<typename T> static bool to(int value);
        template<IsUnsignedOptional T> static bool to(int value) { return value == -1 || to<typename T::value_type>(value); }

        template<> bool to<size_t>(int value) { return value >= 0; }
        template<> bool to<unsigned>(int value) { return value >= 0; }
        template<> bool to<bool>(int value) { return value == 0 || value == 1; }
        template<> bool to<int>(int) { return true; }

        template<typename V> static bool from(std::optional<V> value) { return !value || from(*value); }
        static bool from(size_t value) { return value <= static_cast<size_t>(std::numeric_limits<int>::max()); }
        static bool from(unsigned value) { return value <= static_cast<unsigned>(std::numeric_limits<int>::max()); }
        static bool from(bool) { return true; }
        static bool from(int) { return true; }
    };

    class Message
    {
        using Value = std::variant<int, float, std::string>;

    public:
        Message(const std::string& address) : address(address), size(effectiveStringSize(address.size())) {}

        size_t numValues() const { return values.size(); }
        size_t numRemainingValues() const { return values.size() - readIndex; }
        size_t numBytes() const { return size + typeTagStringSize(values.size()); }
        const std::string& getAddress() const { return address; }

        template<typename ValueType, typename OtherValueType> requires IsSupported<ValueType>
        void pushValue(const OtherValueType& value)
        {
            if constexpr (IsUnsignedOptional<ValueType> && IsUnsignedOptional<OtherValueType>)
            {
                if (!value.has_value())
                {
                    values.push_back(int{ -1 });
                }
                else
                {
                    assert(CanConvertInt::from(value));
                    values.push_back(static_cast<int>(static_cast<typename ValueType::value_type>(*value)));
                }
            }
            else if constexpr (std::is_floating_point_v<ValueType>)
            {
                assert(value <= std::numeric_limits<float>::max());
                values.push_back(static_cast<float>(static_cast<ValueType>(value)));
            }
            else if constexpr (std::is_integral_v<ValueType>)
            {
                assert(CanConvertInt::from(value));
                values.push_back(static_cast<int>(static_cast<ValueType>(value)));
            }
            else
            {
                static_assert(std::is_same_v<ValueType, std::string>);
                values.push_back(value);
            }

            if constexpr (std::is_same_v<ValueType, std::string>)
            {
                size += effectiveStringSize(std::get<std::string>(values.back()).size());
            }
            else
            {
                size += 4;
            }
        }

        template<typename ValueType, typename OtherValueType> requires IsSupported<ValueType>
        [[nodiscard]] Message& withValue(const OtherValueType& value)
        {
            pushValue<ValueType>(value);
            return *this;
        }

        template<typename ValueType> requires IsSupported<ValueType>
        bool holdsValue(size_t index) const
        {
            if constexpr (std::is_same_v<ValueType, AnyValue>)
            {
                return index >= values.size();
            }
            if constexpr (IsUnsignedOptional<ValueType>)
            {
                return index >= values.size()
                    || (std::holds_alternative<int>(values[index])
                        && CanConvertInt::to<ValueType>(std::get<int>(values[index])));
            }
            else if constexpr (std::is_integral_v<ValueType>)
            {
                return index < values.size()
                    && std::holds_alternative<int>(values[index])
                    && CanConvertInt::to<ValueType>(std::get<int>(values[index]));
            }
            else if constexpr (std::is_floating_point_v<ValueType>)
            {
                return index < values.size()
                    && std::holds_alternative<float>(values[index]);
            }
            else
            {
                static_assert(std::is_same_v<ValueType, std::string>);
                return index < values.size()
                    && std::holds_alternative<std::string>(values[index]);
            }
        }

        template<typename ValueType> requires IsSupported<ValueType>
        ValueType getValue(size_t index) const
        {
            if constexpr (IsUnsignedOptional<ValueType>)
            {
                if (index >= values.size())
                {
                    return std::nullopt;
                }
                else
                {
                    using T = typename ValueType::value_type;

                    const int value = std::get<int>(values[index]);
                    assert(CanConvertInt::to<ValueType>(value));
                    if (value < 0) { return std::nullopt; }
                    else { return static_cast<T>(value); }
                }
            }
            else if constexpr (std::is_integral_v<ValueType>)
            {
                const int value = std::get<int>(values[index]);
                assert(CanConvertInt::to<ValueType>(value));
                return static_cast<ValueType>(value);
            }
            else if constexpr (std::is_floating_point_v<ValueType>)
            {
                return static_cast<ValueType>(std::get<float>(values[index]));
            }
            else
            {
                static_assert(std::is_same_v<ValueType, std::string>);
                return std::get<std::string>(values[index]);
            }
        }

        template<typename ValueType> requires IsSupported<ValueType>
        ValueType popValue() const
        {
            return getValue<ValueType>(readIndex++);
        }

        template<typename ...ValueTypes> requires (IsSupported<ValueTypes> && ...)
        bool holdsValues(size_t offset = 0) const
        {
            if constexpr (sizeof...(ValueTypes) == 0)
            {
                return numValues() <= offset;
            }
            else
            {
                return checkValueTypes<ValueTypes...>(offset);
            }
        }

        template<typename ...ValueTypes> requires (IsSupported<ValueTypes> && ...)
        bool holdsRemainingValues() const
        {
            return holdsValues<ValueTypes...>(readIndex);
        }

        const std::vector<Value>& getValues() const { return values; }

    private:
        std::string address;
        std::vector<Value> values;
        size_t size{ 0 };
        mutable size_t readIndex{ 0 };

        template<typename ValueType, typename ...ValueTypes>
        bool checkValueTypes(size_t currentIndex) const
        {
            if (!holdsValue<ValueType>(currentIndex))
            {
                return false;
            }

            if constexpr (sizeof...(ValueTypes) == 0)
            {
                return true;
            }
            else
            {
                return checkValueTypes<ValueTypes...>(currentIndex + 1);
            }
        }

        static size_t effectiveStringSize(size_t numCharacters)
        {
            return (numCharacters + 4) % 4;
        }

        static size_t typeTagStringSize(size_t numValues)
        {
            return effectiveStringSize(numValues + 1);
        }
    };

    class Bundle
    {
    public:
        void pushMessage(const Message& message)
        {
            messages.push_back(message);
            size += message.numBytes() + 4; // element + element size (int32)
        }

        [[nodiscard]] Bundle& withMessage(const Message& message)
        {
            pushMessage(message);
            return *this;
        }

        size_t numBytes() const { return size; }
        const std::vector<Message>& getMessages() const { return messages; }

    private:
        std::vector<Message> messages;
        size_t size{ 16 }; // address ("#bundle") + timetag
    };

    class ReaderBase
    {
    public:
        virtual ~ReaderBase() = default;

        virtual bool startReading(unsigned port) = 0;

        bool addHandler(const std::string& address, std::function<void(const Message&)> handler)
        {
            if (handlers.find(address) == handlers.end())
            {
                handlers[address] = handler;
                return true;
            }

            return false;
        }

        void addDefaultHandler(std::function<void(const Message&)> handler)
        {
            defaultHandler = handler;
        }

    protected:
        bool handleMessage(const Message& message)
        {
            if (auto handler = handlers.find(message.getAddress()); handler != handlers.end())
            {
                handler->second(message);
                return true;
            }

            if (defaultHandler)
            {
                defaultHandler(message);
                return true;
            }

            return false;
        }

    private:
        std::function<void(const Message&)> defaultHandler;
        std::map<std::string, std::function<void(const Message&)>> handlers;
    };

    class WriterBase
    {
    public:
        virtual ~WriterBase() = default;

        virtual bool startWriting(const std::string& destinationAddress, unsigned destinationPort) = 0;

        virtual bool write(const Message& message) = 0;
        virtual bool write(const Bundle& message) = 0;
    };
}
