#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

// Barra de abajo del plugin: "fichas" que se arrastran a FL.
// El motor deja en <datos>/arrastre.json el WAV del pad seleccionado y el MIDI de la parte elegida.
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
        g.setColour (juce::Colour (0xff1a1d25));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (ok ? color : juce::Colour (0xff2a2f3b));
        g.drawRoundedRectangle (r, 8.0f, 1.5f);

        auto t = getLocalBounds().reduced (10, 0);
        g.setColour (ok ? color : juce::Colour (0xff555b6b));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (icono, t.removeFromLeft (52), juce::Justification::centredLeft);
        g.setColour (ok ? juce::Colour (0xffe8eaf0) : juce::Colour (0xff555b6b));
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
        startTimer (300);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff0b0c10));
        g.setColour (juce::Colour (0xff8a90a2));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("Arrastra a FL:", getLocalBounds().reduced (14, 0).removeFromLeft (110),
                    juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 7);
        r.removeFromLeft (100);
        auto mitad = (r.getWidth() - 10) / 2;
        pad.setBounds (r.removeFromLeft (mitad));
        r.removeFromLeft (10);
        midi.setBounds (r);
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
    }

    juce::File datos;
    juce::Time visto;
    FichaArrastre pad { "AUDIO", juce::Colour (0xffff5a36) };
    FichaArrastre midi { "MIDI", juce::Colour (0xff7cff6b) };
};
