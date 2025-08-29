#pragma once

#include <JuceHeader.h>

#include "OSCBase.h"

namespace OSC
{
    class Implementation
    {
    public:
        template<bool UseMessageLoop = true>
        class Reader :
            public OSC::ReaderBase,
            private juce::OSCReceiver,
            private juce::OSCReceiver::Listener<std::conditional_t<UseMessageLoop, juce::OSCReceiver::MessageLoopCallback, juce::OSCReceiver::RealtimeCallback>>
        {
        public:
            Reader()
            {
                addListener(this);
                udpSocket.setEnablePortReuse(false);
                connectToSocket(udpSocket);
            }

            bool startReading(unsigned port) override
            {
                return udpSocket.bindToPort(port);
            }

        private:
            juce::DatagramSocket udpSocket;

            void oscMessageReceived(const juce::OSCMessage& message) final
            {
                OSC::Message oscMessage(message.getAddressPattern().toString().toStdString());

                for (const auto& value : message)
                {
                    if (value.isInt32()) { oscMessage.pushValue<int>(value.getInt32()); }
                    else if (value.isFloat32()) { oscMessage.pushValue<float>(value.getFloat32()); }
                    else if (value.isString()) { oscMessage.pushValue<std::string>(value.getString().toStdString()); }
                }

                handleMessage(oscMessage);
            }

            void oscBundleReceived(const juce::OSCBundle& bundle) final
            {
                for (const auto& element : bundle)
                {
                    if (element.isBundle())
                    {
                        oscBundleReceived(element.getBundle());
                    }
                    else if (element.isMessage())
                    {
                        oscMessageReceived(element.getMessage());
                    }
                }
            }
        };

        class Writer :
            public OSC::WriterBase,
            private juce::OSCSender
        {
        public:
            bool startWriting(const std::string& destinationAddress, unsigned destinationPort) override
            {
                return connect(destinationAddress, destinationPort);
            }

            bool write(const OSC::Message& message) override
            {
                return send(toNativeMessage(message));
            }

            bool write(const OSC::Bundle& bundle) override
            {
                return send(toNativeBundle(bundle));
            }

        private:
            static juce::OSCMessage toNativeMessage(const OSC::Message& message)
            {
                juce::OSCMessage oscMessage({ message.getAddress() });

                for (size_t i = 0; i < message.numValues(); ++i)
                {
                    if (message.holdsValue<int>(i)) { oscMessage.addInt32(message.getValue<int>(i)); }
                    else if (message.holdsValue<float>(i)) { oscMessage.addFloat32(message.getValue<float>(i)); }
                    else if (message.holdsValue<std::string>(i)) { oscMessage.addString(message.getValue<std::string>(i)); }
                }

                return oscMessage;
            }

            static juce::OSCBundle toNativeBundle(const OSC::Bundle& bundle)
            {
                juce::OSCBundle oscBundle;

                for (const auto& message : bundle.getMessages())
                {
                    oscBundle.addElement(toNativeMessage(message));
                }

                return oscBundle;
            }
        };
    };
}
