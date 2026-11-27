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

    void setColor (juce::Colour c) { if (c != color) { color = c; repaint(); } }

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

        const bool chica = getWidth() < 110;
        auto t = getLocalBounds().reduced (chica ? 6 : 10, 0);
        g.setColour (ok ? color : juce::Colour (0xff555b6b));
        g.setFont (juce::FontOptions (chica ? 10.0f : 13.0f, juce::Font::bold));
        g.drawText (icono, chica ? t.removeFromTop (getHeight() / 2).withTrimmedTop (3) : t.removeFromLeft (52),
                    chica ? juce::Justification::bottomLeft : juce::Justification::centredLeft);
        g.setColour (ok ? juce::Colour (0xffe6edf7) : juce::Colour (0xff555b6b));
        g.setFont (juce::FontOptions (chica ? 10.0f : 13.0f));
        g.drawText (ok ? etiqueta : juce::String (chica ? "-" : "(nada seleccionado)"), t,
                    chica ? juce::Justification::topLeft : juce::Justification::centredLeft, true);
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
        for (int i = 0; i < 12; ++i)
        {
            auto* f = pads.add (new FichaArrastre (juce::String (i + 1), juce::Colour (0xff2f7dff)));
            addAndMakeVisible (f);
        }
        addAndMakeVisible (midi);
        addAndMakeVisible (loop);
        startTimer (300);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff06080c));
        g.setColour (juce::Colour (0xff8c9bb3));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("Arrastra al DAW:", getLocalBounds().reduced (12, 0).removeFromLeft (110),
                    juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 7);
        r.removeFromLeft (104);
        auto ancho = r.getWidth();
        auto lado = juce::jlimit (130, 220, ancho / 6);   // MIDI y LOOP
        loop.setBounds (r.removeFromRight (lado));
        r.removeFromRight (8);
        midi.setBounds (r.removeFromRight (lado));
        r.removeFromRight (12);
        auto w = (r.getWidth() - 11 * 4) / 12;
        for (auto* f : pads)
        {
            f->setBounds (r.removeFromLeft (w));
            r.removeFromLeft (4);
        }
    }

private:
    static juce::Colour colorDe (const juce::String& clase)
    {
        if (clase == "Kick")   return juce::Colour (0xff2f6bff);
        if (clase == "Snare")  return juce::Colour (0xffe4eeff);
        if (clase == "Clap")   return juce::Colour (0xff9a6bff);
        if (clase == "Hat")    return juce::Colour (0xff33c8ff);
        if (clase == "Tom")    return juce::Colour (0xffff9a3c);
        if (clase == "Cymbal") return juce::Colour (0xffc7b8ff);
        return juce::Colour (0xff7f9fc4);
    }

    // las fichas de los 12 pads: copia cada WAV del sampler con su nombre para que en el DAW se entienda
    void actualizarPads()
    {
        auto carpeta = datos.getChildFile ("pads");
        auto version = carpeta.getChildFile ("version.txt").getLastModificationTime();
        if (version == vistoPads)
            return;
        vistoPads = version;
        auto json = juce::JSON::parse (carpeta.getChildFile ("pads.json"));
        auto destino = datos.getChildFile ("arrastre_pads");
        destino.deleteRecursively();
        destino.createDirectory();
        for (auto* f : pads)
            f->setArchivo ({}, {});
        if (auto* lista = json.getProperty ("pads", juce::var()).getArray())
        {
            for (auto& p : *lista)
            {
                int k = (int) p.getProperty ("pad", -1);
                if (k < 0 || k >= pads.size())
                    continue;
                auto nombre = p.getProperty ("nombre", "Pad").toString();
                auto origen = carpeta.getChildFile (juce::String::formatted ("pad_%02d.wav", k));
                auto copia = destino.getChildFile (juce::File::createLegalFileName (nombre.isEmpty() ? "Pad " + juce::String (k + 1) : nombre) + ".wav");
                if (copia.existsAsFile())
                    copia = destino.getChildFile (juce::File::createLegalFileName (nombre) + " " + juce::String (k + 1) + ".wav");
                if (origen.copyFileTo (copia))
                {
                    pads[k]->setColor (colorDe (p.getProperty ("clase", "").toString()));
                    pads[k]->setArchivo (copia, nombre);
                }
            }
        }
    }

    void timerCallback() override
    {
        actualizarPads();
        auto f = datos.getChildFile ("arrastre.json");
        auto t = f.getLastModificationTime();
        if (t == visto)
            return;
        visto = t;
        auto j = juce::JSON::parse (f);
        midi.setArchivo (juce::File (j.getProperty ("midi", "").toString()), j.getProperty ("midi_nombre", "").toString());
        loop.setArchivo (juce::File (j.getProperty ("loop", "").toString()), j.getProperty ("loop_nombre", "").toString());
    }

    juce::File datos;
    juce::Time visto;
    juce::OwnedArray<FichaArrastre> pads;
    juce::Time vistoPads;
    FichaArrastre midi { "MIDI", juce::Colour (0xff8ec9ff) };
    FichaArrastre loop { "LOOP", juce::Colour (0xff9a6bff) };
};
