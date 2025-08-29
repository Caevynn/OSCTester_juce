#pragma once

#include <JuceHeader.h>

class GroupWithBorder : public juce::GroupComponent
{
public:
	static constexpr int TotalBorderHeight = 25;
	static constexpr int TotalBorderWidth = 20;

	GroupWithBorder(const std::string& name)
	{
		juce::GroupComponent::setText(name);
		juce::GroupComponent::setTextLabelPosition(juce::Justification::centred);
	}

protected:
	virtual void resized(juce::Rectangle<int> area) = 0;

private:
	void resized() final
	{
		auto area = getLocalBounds().reduced(10);
		area.removeFromTop(5);
		resized(area);
	}
};
