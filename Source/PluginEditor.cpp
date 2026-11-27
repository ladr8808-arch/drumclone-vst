#include "PluginEditor.h"

static juce::WebBrowserComponent::Options opcionesWeb()
{
    using O = juce::WebBrowserComponent::Options;
    auto datos = DrumCloneProcessor::carpetaDatos().getChildFile ("webview");
    datos.createDirectory();

   #if JUCE_WINDOWS
    return O{}
        .withBackend (O::Backend::webview2)
        .withWinWebView2Options (O::WinWebView2{}.withUserDataFolder (datos))
        .withKeepPageLoadedWhenBrowserIsHidden();
   #else
    juce::ignoreUnused (datos);
    return O{}.withKeepPageLoadedWhenBrowserIsHidden();
   #endif
}

DrumCloneEditor::DrumCloneEditor (DrumCloneProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    web = std::make_unique<juce::WebBrowserComponent> (opcionesWeb());
    addChildComponent (*web);
    addAndMakeVisible (barra);

    setResizable (true, true);
    setResizeLimits (980, 640, 2400, 1600);
    setSize (1280, 820);

    mensaje = "Encendiendo el motor de OVNI Drum Extractor...";
    startTimer (700);
    timerCallback();
}

DrumCloneEditor::~DrumCloneEditor()
{
    stopTimer();
}

void DrumCloneEditor::timerCallback()
{
    if (cargado)
        return;

    if (DrumCloneProcessor::motorEncendido())
    {
        web->goToURL ("http://127.0.0.1:8765/?vst=1");
        web->setVisible (true);
        cargado = true;
        stopTimer();
        repaint();
        return;
    }

    ++intentos;
    if (intentos == 2)
        proc.encenderMotor();

    if (proc.estado().isNotEmpty())
        mensaje = proc.estado();

    if (intentos > 60)
        mensaje = "El motor no responde. Abre DrumClone (.bat / .command, en la carpeta Drumclone del escritorio) "
                  "y luego cierra y abre esta ventana del plugin.";
    repaint();
}

void DrumCloneEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0c10));
    if (cargado)
        return;

    auto r = getLocalBounds().withTrimmedBottom (48).reduced (40);
    g.setColour (juce::Colour (0xff7cff6b));
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("DRUMCLONE", r.removeFromTop (60), juce::Justification::centred);

    g.setColour (juce::Colour (0xffe8eaf0));
    g.setFont (juce::FontOptions (16.0f));
    g.drawFittedText (mensaje + "\n\n(la primera vez tarda unos segundos)",
                      r.removeFromTop (120), juce::Justification::centred, 4);

    g.setColour (juce::Colour (0xff8a90a2));
    g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText ("Pads cargados en el sampler: " + juce::String (proc.padsCargados()),
                      r.removeFromTop (30), juce::Justification::centred, 1);
}

void DrumCloneEditor::resized()
{
    auto r = getLocalBounds();
    barra.setBounds (r.removeFromBottom (48));
    web->setBounds (r);
}
