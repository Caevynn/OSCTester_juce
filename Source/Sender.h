#pragma once

#include "Components/GroupWithBorder.h"

#include "OSC/OSCImplementation.h"

class Sender : public GroupWithBorder
{
public:
	Sender() : GroupWithBorder("Sender")
	{
        messageEdit.setTextToShowWhenEmpty("/example/address -1 23.45 Text \"Quoted text\"", juce::Colours::grey);
        messageEdit.onReturnKey = [this]() { sendButton.onClick(); };
        addAndMakeVisible(messageEdit);

        ipEdit.setTextToShowWhenEmpty("IP address", juce::Colours::grey);
        ipEdit.setText("127.0.0.1");
        addAndMakeVisible(ipEdit);

        portEdit.setTextToShowWhenEmpty("Port", juce::Colours::grey);
        portEdit.setText("27388");
        portEdit.setInputRestrictions(5, "0123456789");
        addAndMakeVisible(portEdit);

        sendButton.setButtonText("Send");
        sendButton.onClick = [this]()
            {
                std::string address = ipEdit.getText().toStdString();
                unsigned port = static_cast<unsigned>(portEdit.getText().getIntValue());

                const auto tokens = juce::StringArray::fromTokens(messageEdit.getText(), true);

                if (tokens.isEmpty())
                {
                    return;
                }

                if (!tokens[0].startsWithChar('/'))
                {
                    juce::AlertWindow::showAsync(juce::MessageBoxOptions().withButton("Ok").withMessage("OSC address must start with \"/\""), nullptr);
                    return;
                }

                OSC::Message message(tokens[0].toStdString());

                bool isAddress{ true };
                for (auto& token : tokens)
                {
                    if (isAddress)
                    {
                        isAddress = false;
                        continue;
                    }

                    if (isInt(token.toStdString()))
                    {
                        message.pushValue<int>(token.getIntValue());
                    }
                    else if (isFloat(token.toStdString()))
                    {
                        message.pushValue<float>(token.replaceCharacter(',', '.').getFloatValue());
                    }
                    else if (!token.isEmpty())
                    {
                        message.pushValue<std::string>(token.unquoted().toStdString());
                    }
                }

                if (!writer.startWriting(address, port))
                {
                    juce::AlertWindow::showAsync(juce::MessageBoxOptions().withButton("Ok").withMessage("Failed to write"), nullptr);
                    return;
                }
                writer.write(message);
            };
        addAndMakeVisible(sendButton);
	}

private:
	juce::TextEditor messageEdit;
	juce::TextEditor ipEdit;
	juce::TextEditor portEdit;
	juce::TextButton sendButton;

	OSC::Implementation::Writer writer;

    static bool isInt(const std::string& text)
    {
        if (!std::isdigit(text[0]) && text[0] != '-')
        {
            return false;
        }

        for (size_t i = 1; i < text.size(); ++i)
        {
            if (!std::isdigit(text[i]))
            {
                return false;
            }
        }

        return true;
    }

    static bool isFloat(const std::string& text)
        {
            if (!std::isdigit(text[0]) && text[0] != '-')
            {
                return false;
            }

            bool hasComma = false;

            for (size_t i = 1; i < text.size(); ++i)
            {
                if (text[i] == '.' || text[i] == ',')
                {
                    if (hasComma)
                    {
                        return false;
                    }

                    hasComma = true;
                    continue;
                }

                if (!std::isdigit(text[i]))
                {
                    return false;
                }
            }

            return hasComma;
        };

	void resized(juce::Rectangle<int> area) final
	{
        messageEdit.setBounds(area.removeFromTop(25).reduced(2));

        auto writerRow = area.removeFromTop(25).removeFromRight(area.getWidth() / 2);
        ipEdit.setBounds(writerRow.removeFromLeft(writerRow.getWidth() / 2).reduced(2));
        portEdit.setBounds(writerRow.removeFromLeft(writerRow.getWidth() / 2).reduced(2));
        sendButton.setBounds(writerRow.reduced(2));
	}
};
