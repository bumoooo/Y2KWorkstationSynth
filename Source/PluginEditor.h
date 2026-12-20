#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "LcdScreen.h"
#include "PluginProcessor.h"
#include "Y2KLookAndFeel.h"

class Y2KEditor : public juce::AudioProcessorEditor,
                  private juce::ChangeListener
{
public:
    explicit Y2KEditor (Y2KProcessor&);
    ~Y2KEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    //==========================================================================
    struct Ctl
    {
        virtual ~Ctl() = default;
        virtual void setBounds (juce::Rectangle<int>) = 0;
    };

    struct Knob : Ctl
    {
        Knob (juce::Component& parent, juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& title);
        void setBounds (juce::Rectangle<int> area) override;

        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Selector : Ctl
    {
        Selector (juce::Component& parent, juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& title);
        void setBounds (juce::Rectangle<int> area) override;

        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    struct Toggle : Ctl
    {
        Toggle (juce::Component& parent, juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& title);
        void setBounds (juce::Rectangle<int> area) override { button.setBounds (area); }

        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    void addKnob (const char* pid, const juce::String& title);
    void addSelector (const char* pid, const juce::String& title);
    void addToggle (const char* pid, const juce::String& title);
    void place (const char* pid, juce::Rectangle<int> area);
    void placeKnobs (std::initializer_list<const char*> ids, juce::Rectangle<int> area);

    void changeListenerCallback (juce::ChangeBroadcaster*) override { syncPresetBox(); }
    void syncPresetBox();
    void stepPreset (int delta);
    void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title) const;

    //==========================================================================
    Y2KProcessor& processor;
    y2k::Y2KLookAndFeel lookAndFeel;

    LcdScreen lcd;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    std::map<std::string, std::unique_ptr<Ctl>> ctls;

    struct Panel   { juce::Rectangle<int> rect; juce::String title; };
    struct Caption { juce::Rectangle<int> rect; juce::String text; };
    std::vector<Panel> panels;
    std::vector<Caption> captions;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Y2KEditor)
};
