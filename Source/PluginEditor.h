#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class DrumCloneEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit DrumCloneEditor (DrumCloneProcessor&);
    ~DrumCloneEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    DrumCloneProcessor& proc;
    std::unique_ptr<juce::WebBrowserComponent> web;
    juce::String mensaje;
    bool cargado = false;
    int intentos = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumCloneEditor)
};
