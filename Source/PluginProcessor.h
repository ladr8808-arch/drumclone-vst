#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

// DrumClone VST3 (prueba hibrida)
// - La ventana es la misma interfaz web del motor en Python (localhost:8765).
// - El motor deja los pads renderizados en %APPDATA%\DrumClone\pads\
// - Este plugin los carga en un sampler: pad 1 = nota 36 (C3 en FL), pad 2 = 37...
class DrumCloneProcessor : public juce::AudioProcessor,
                           private juce::Timer
{
public:
    DrumCloneProcessor();
    ~DrumCloneProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DrumClone"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    static juce::File carpetaDatos();
    static bool motorEncendido();
    void encenderMotor();

    juce::String estado() const { return estadoTexto; }
    int padsCargados() const { return numPads; }

private:
    void timerCallback() override;
    void recargarPads();

    juce::Synthesiser synth;
    juce::AudioFormatManager formatos;
    juce::Time ultimaVersion;
    juce::ChildProcess motor;
    std::atomic<int> numPads { 0 };
    juce::String estadoTexto;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumCloneProcessor)
};
