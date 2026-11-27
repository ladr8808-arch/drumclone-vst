#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

// Barra de abajo del plugin: "fichas" que se arrastran al DAW (FL, Ableton...).
// El motor deja en <datos>/arrastre.json el WAV del pad, el MIDI y el LOOP con efectos.
class FichaArrastre : public juce::Component
{
public:
    FichaArrastre (juce::String icono, juce::Colour color) : icono (std::move (icono)), color (color)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }

    void setArchivo (const juce::File& f, const juce::String& texto)
    {
        if (f == archivo && texto == etiqueta)
            return;
        archivo = f;
        etiqueta = texto;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        bool ok = archivo.existsAsFile();
        g.setColour (juce::Colour (0xff121822));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (ok ? color : juce::Colour (0xff2a2f3b));
        g.drawRoundedRectangle (r, 8.0f, 1.5f);

        auto t = getLocalBounds().reduced (10, 0);
        g.setColour (ok ? color : juce::Colour (0xff555b6b));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (icono, t.removeFromLeft (52), juce::Justification::centredLeft);
        g.setColour (ok ? juce::Colour (0xffe6edf7) : juce::Colour (0xff555b6b));
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (ok ? etiqueta : juce::String ("(nada seleccionado)"), t, juce::Justification::centredLeft, true);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (arrastrando || e.getDistanceFromDragStart() < 6 || ! archivo.existsAsFile())
            return;
        arrastrando = true;
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ archivo.getFullPathName() }, false, this,
                                                                   [this] { arrastrando = false; });
    }

    void mouseUp (const juce::MouseEvent&) override { arrastrando = false; }

private:
    juce::String icono, etiqueta;
    juce::Colour color;
    juce::File archivo;
    bool arrastrando = false;
};

class BarraArrastre : public juce::Component,
                      private juce::Timer
{
public:
    explicit BarraArrastre (juce::File datosDir) : datos (std::move (datosDir))
    {
        addAndMakeVisible (pad);
        addAndMakeVisible (midi);
        addAndMakeVisible (loop);
        startTimer (300);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff06080c));
        g.setColour (juce::Colour (0xff8c9bb3));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("Arrastra al DAW:", getLocalBounds().reduced (14, 0).removeFromLeft (120),
                    juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 7);
        r.removeFromLeft (112);
        auto tercio = (r.getWidth() - 20) / 3;
        pad.setBounds (r.removeFromLeft (tercio));
        r.removeFromLeft (10);
        midi.setBounds (r.removeFromLeft (tercio));
        r.removeFromLeft (10);
        loop.setBounds (r);
    }

private:
    void timerCallback() override
    {
        auto f = datos.getChildFile ("arrastre.json");
        auto t = f.getLastModificationTime();
        if (t == visto)
            return;
        visto = t;
        auto j = juce::JSON::parse (f);
        pad.setArchivo (juce::File (j.getProperty ("wav", "").toString()), j.getProperty ("wav_nombre", "").toString());
        midi.setArchivo (juce::File (j.getProperty ("midi", "").toString()), j.getProperty ("midi_nombre", "").toString());
        loop.setArchivo (juce::File (j.getProperty ("loop", "").toString()), j.getProperty ("loop_nombre", "").toString());
    }

    juce::File datos;
    juce::Time visto;
    FichaArrastre pad { "AUDIO", juce::Colour (0xff2f7dff) };
    FichaArrastre midi { "MIDI", juce::Colour (0xff8ec9ff) };
    FichaArrastre loop { "LOOP", juce::Colour (0xff9a6bff) };
};
