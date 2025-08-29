#pragma once

#include <JuceHeader.h>

#include <chrono>

class ConsoleOutput : public juce::Component
{
    class Time
    {
    private:
        using Clock = std::chrono::steady_clock;
        using TimeBase = std::chrono::nanoseconds;

    public:
        using Point = std::chrono::time_point<Clock>;
        using Duration = double;

        static Point now() { return Clock::now(); }
        static Duration duration(const Point& start, const Point& end) { return static_cast<Duration>(std::chrono::duration_cast<TimeBase>(end - start).count()) / 1e9; }
        static Duration sinceEpoch(const Point& timePoint = now()) { return static_cast<Duration>(std::chrono::duration_cast<TimeBase>(timePoint.time_since_epoch()).count()) / 1e9; }
        static Duration sinceStart(const Point& timePoint = now()) { return static_cast<Duration>(std::chrono::duration_cast<TimeBase>(timePoint - programStart).count()) / 1e9; }

        class Measurement
        {
        public:
            void setStart() { startPoint = Time::now(); }
            void setEnd() { endPoint = Time::now(); }

            Point getStart() const { return startPoint; }
            Point getEnd() const { return endPoint; }

            Duration getDuration() const { return duration(startPoint, endPoint); }
            Duration getDistance(const Measurement& other) const { return duration(other.getStart(), startPoint); }

        private:
            Point startPoint, endPoint;
        };

    private:
        static inline Point programStart{ now() };
    };

public:
    ConsoleOutput()
    {
        text.setMultiLine(true);
        text.setReturnKeyStartsNewLine(true);
        text.setReadOnly(true);
        text.setScrollbarsShown(true);
        text.setCaretVisible(false);
        text.setPopupMenuEnabled(true);
        text.setScrollToShowCursor(true);
        text.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), juce::Font::getDefaultStyle(), 12.0f)));
        text.setLineSpacing(1.5f);
        addAndMakeVisible(text);

        toggleButton.setTitle("Follow new lines");
        toggleButton.setButtonText("Follow new lines");
        toggleButton.setToggleState(true, juce::NotificationType::dontSendNotification);
        toggleButton.onClick = [this]() { text.setScrollToShowCursor(toggleButton.getToggleState()); };
        addAndMakeVisible(toggleButton);

        clearButton.setButtonText("Clear");
        clearButton.onClick = [this]() { text.clear(); };
        addAndMakeVisible(clearButton);
    }

    void addError(const std::string& error)
    {
        text.setColour(juce::TextEditor::textColourId, juce::Colours::red);
        addLine(error);
        text.setColour(juce::TextEditor::textColourId, getLookAndFeel().findColour(juce::TextEditor::textColourId));
    }

    void addLine(const std::string& line)
    {
        Time::Duration timeSinceStart = Time::sinceStart(Time::now());
        unsigned seconds = static_cast<unsigned>(timeSinceStart);
        unsigned microseconds = static_cast<unsigned>((timeSinceStart - seconds) * 1000000);

        std::string secondsString = std::to_string(seconds);
        std::string microsecondsString = std::to_string(microseconds);
        std::string leadingZerosString = std::string(6 - microsecondsString.size(), '0');
        std::string timeString = "[" + secondsString + "." + leadingZerosString + microsecondsString + "]";

        text.moveCaretToEnd();
        text.insertTextAtCaret(" " + timeString + " " + line + "\n");
    }

private:
    juce::TextEditor text;
    juce::ToggleButton toggleButton;
    juce::TextButton clearButton;

    void resized() override
    {
        auto area = getLocalBounds();

        auto bottomArea = area.removeFromBottom(30);

        clearButton.setBounds(bottomArea.removeFromRight(150).reduced(3));
        toggleButton.setBounds(bottomArea.reduced(3));
        text.setBounds(area.reduced(3));
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
    }
};
