#include "MainComponent.h"

MainComponent::MainComponent()
{
    addAndMakeVisible(sender);
    addAndMakeVisible(receiver);

    setSize (600, 400);
}

MainComponent::~MainComponent()
{
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    sender.setBounds(area.removeFromTop(GroupWithBorder::TotalBorderHeight + 50));
    receiver.setBounds(area);
}
