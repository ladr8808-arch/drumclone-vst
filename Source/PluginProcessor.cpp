#include "PluginProcessor.h"
#include "PluginEditor.h"

OvniProcessor::OvniProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    formatos.registerBasicFormats();

    for (int i = 0; i < 32; ++i)
        synth.addVoice (new juce::SamplerVoice());

    encenderMotor();
    recargarPads();
    startTimer (600);
}

OvniProcessor::~OvniProcessor()
{
    stopTimer();
}

juce::File OvniProcessor::carpetaDatos()
{
   #if JUCE_MAC
    // ~/Library/Application Support/OVNI Drum Extractor (igual que el motor en Python)
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Application Support").getChildFile ("OVNI Drum Extractor");
   #else
    // %APPDATA%\OVNI Drum Extractor
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("OVNI Drum Extractor");
   #endif
}

bool OvniProcessor::motorEncendido()
{
    juce::StreamingSocket s;
    return s.connect ("127.0.0.1", 8765, 250);
}

void OvniProcessor::encenderMotor()
{
    if (motorEncendido())
        return;

    // el lanzador guarda aqui la carpeta del motor la primera vez que se abre
    auto ruta = carpetaDatos().getChildFile ("ruta.txt").loadFileAsString().trim();
    juce::File dir (ruta);
   #if JUCE_WINDOWS
    auto python = dir.getChildFile ("venv").getChildFile ("Scripts").getChildFile ("pythonw.exe");
   #else
    auto python = dir.getChildFile ("venv").getChildFile ("bin").getChildFile ("python");
   #endif
    auto script = dir.getChildFile ("ovni_servidor.py");

    if (ruta.isEmpty() || ! python.existsAsFile() || ! script.existsAsFile())
    {
        estadoTexto = "No encuentro el motor. Abre OVNI Drum Extractor (.bat en Windows / .command en Mac) una vez y vuelve a cargar el plugin.";
        return;
    }

    juce::StringArray cmd { python.getFullPathName(), script.getFullPathName(), "--sin-navegador" };
    if (motor.start (cmd, 0))
        estadoTexto = "Encendiendo el motor de OVNI Drum Extractor...";
    else
        estadoTexto = "No pude encender el motor.";
}

void OvniProcessor::timerCallback()
{
    auto version = carpetaDatos().getChildFile ("pads").getChildFile ("version.txt");
    if (version.existsAsFile() && version.getLastModificationTime() != ultimaVersion)
        recargarPads();
}

void OvniProcessor::recargarPads()
{
    auto carpeta = carpetaDatos().getChildFile ("pads");
    auto version = carpeta.getChildFile ("version.txt");
    ultimaVersion = version.getLastModificationTime();

    auto json = juce::JSON::parse (carpeta.getChildFile ("pads.json"));
    auto* lista = json.getProperty ("pads", juce::var()).getArray();

    juce::OwnedArray<juce::SamplerSound> nuevos;
    if (lista != nullptr)
    {
        for (auto& p : *lista)
        {
            int pad  = (int) p.getProperty ("pad", -1);
            int nota = (int) p.getProperty ("nota", 36 + pad);
            auto wav = carpeta.getChildFile (juce::String::formatted ("pad_%02d.wav", pad));
            std::unique_ptr<juce::AudioFormatReader> lector (formatos.createReaderFor (wav));
            if (lector == nullptr)
                continue;

            // banco A: el pad suena en todas las octavas (sin cambiar el tono: cada octava es su propia nota raíz)
            const bool todas = (bool) p.getProperty ("todas", false);
            for (int n = 0; n < 128; ++n)
            {
                if (todas ? (n % 12 != pad % 12) : (n != nota))
                    continue;
                juce::BigInteger notas;
                notas.setBit (n);
                nuevos.add (new juce::SamplerSound (p.getProperty ("nombre", "pad").toString(),
                                                    *lector, notas, n,
                                                    0.0,   // attack (ya viene en el wav)
                                                    0.005, // release
                                                    12.0)); // max segundos
            }
        }
    }

    synth.clearSounds();
    int n = nuevos.size();
    while (nuevos.size() > 0)
        synth.addSound (nuevos.removeAndReturn (0));
    numPads = n;
}

void OvniProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
}

bool OvniProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void OvniProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // modo one-shot: el golpe suena completo aunque la nota en FL sea cortita
    juce::MidiBuffer soloNotasOn;
    for (const auto meta : midi)
    {
        auto m = meta.getMessage();
        if (! m.isNoteOff())
            soloNotasOn.addEvent (m, meta.samplePosition);
    }

    synth.renderNextBlock (buffer, soloNotasOn, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* OvniProcessor::createEditor()
{
    return new OvniEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OvniProcessor();
}
