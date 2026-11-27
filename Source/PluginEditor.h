#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "Arrastre.h"

class OvniEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit OvniEditor (OvniProcessor&);
    ~OvniEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    OvniProcessor& proc;
    std::unique_ptr<juce::WebBrowserComponent> web;
    BarraArrastre barra { OvniProcessor::carpetaDatos() };
    juce::String mensaje;
    bool cargado = false;
    int intentos = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OvniEditor)
};
