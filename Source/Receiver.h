#pragma once

#include "Components/GroupWithBorder.h"
#include "Components/ConsoleOutput.h"

#include "OSC/OSCImplementation.h"

class Receiver : public GroupWithBorder
{
public:
	Receiver() : GroupWithBorder("Receiver")
	{
        portEdit.setTextToShowWhenEmpty("Port", juce::Colours::grey);
        portEdit.setText("27388");
        portEdit.setInputRestrictions(5, "0123456789");
        addAndMakeVisible(portEdit);

        listenButton.setButtonText("Listen");
        listenButton.onClick = [this]()
            {
                int port = portEdit.getText().getIntValue();
                reader.reset(new OSC::Implementation::Reader<true>());

                reader->addDefaultHandler([this](const OSC::Message& msg)
                    {
                        std::stringstream content;

                        content << msg.getAddress();

                        for (const auto& value : msg.getValues())
                        {
                            if (std::holds_alternative<int>(value))
                            {
                                content << " " << std::get<int>(value);
                            }
                            else if (std::holds_alternative<float>(value))
                            {
                                content << " " << std::get<float>(value);
                            }
                            else if (std::holds_alternative<std::string>(value))
                            {
                                content << " \"" << std::get<std::string>(value) << "\"";
                            }
                        }

                        console.addLine(content.str());
                    });

                if (reader->startReading(port))
                {
                    console.addLine("Listening to port " + std::to_string(port));
                }
                else
                {
                    console.addError("Failed to open port " + std::to_string(port));
                }
            };
        addAndMakeVisible(listenButton);

        addAndMakeVisible(console);
	}

private:
	juce::TextEditor portEdit;
	juce::TextButton listenButton;
	ConsoleOutput console;

	std::unique_ptr<OSC::Implementation::Reader<true>> reader;

	void resized(juce::Rectangle<int> area) final
	{
		auto readerRow = area.removeFromTop(25).removeFromRight(area.getWidth() / 2);
		readerRow = readerRow.removeFromRight(readerRow.getWidth() / 2);
		portEdit.setBounds(readerRow.removeFromLeft(readerRow.getWidth() / 2).reduced(2));
		listenButton.setBounds(readerRow.reduced(2));

		console.setBounds(area);
	}
};
