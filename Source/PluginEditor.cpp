#include "PluginEditor.h"

// arrastrar un pad desde la ventana al DAW: la página llama a "arrastrarPad" (índice, nombre)
// y el plugin arrastra el WAV ya renderizado del pad con su nombre.
static void arrastrarPad (const juce::Array<juce::var>& args, juce::Component* desde)
{
    if (args.size() < 1 || desde == nullptr)
        return;
    const int pad = (int) args[0];
    auto nombre = juce::File::createLegalFileName (args.size() > 1 ? args[1].toString() : juce::String ("Pad"));
    if (nombre.isEmpty())
        nombre = "Pad";
    auto datos = OvniProcessor::carpetaDatos();
    auto origen = datos.getChildFile ("pads").getChildFile (juce::String::formatted ("pad_%02d.wav", pad));
    if (! origen.existsAsFile())
        return;
    auto carpeta = datos.getChildFile ("arrastre_pads");
    carpeta.createDirectory();
    auto destino = carpeta.getChildFile (nombre + ".wav");
    destino.deleteFile();
    if (! origen.copyFileTo (destino))
        return;
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ destino.getFullPathName() }, false, desde);
}

static juce::WebBrowserComponent::Options opcionesWeb (juce::Component* editor)
{
    using O = juce::WebBrowserComponent::Options;
    auto datos = OvniProcessor::carpetaDatos().getChildFile ("webview");
    datos.createDirectory();
    auto nativo = [editor] (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion listo)
    {
        arrastrarPad (args, editor);
        listo ({});
    };

   #if JUCE_WINDOWS
    return O{}
        .withBackend (O::Backend::webview2)
        .withWinWebView2Options (O::WinWebView2{}.withUserDataFolder (datos))
        .withNativeIntegrationEnabled()
        .withNativeFunction ("arrastrarPad", nativo)
        .withKeepPageLoadedWhenBrowserIsHidden();
   #else
    juce::ignoreUnused (datos);
    return O{}.withNativeIntegrationEnabled()
              .withNativeFunction ("arrastrarPad", nativo)
              .withKeepPageLoadedWhenBrowserIsHidden();
   #endif
}

OvniEditor::OvniEditor (OvniProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    web = std::make_unique<juce::WebBrowserComponent> (opcionesWeb (this));
    addChildComponent (*web);
    addAndMakeVisible (barra);

    setResizable (true, true);
    setResizeLimits (980, 640, 2400, 1600);
    setSize (1280, 820);

    mensaje = "Encendiendo el motor de OVNI Drum Extractor...";
    startTimer (700);
    timerCallback();
}

OvniEditor::~OvniEditor()
{
    stopTimer();
}

void OvniEditor::timerCallback()
{
    if (cargado)
        return;

    if (OvniProcessor::motorEncendido())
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
        mensaje = "El motor no responde. Abre OVNI Drum Extractor (.bat / .command) "
                  "y luego cierra y abre esta ventana del plugin.";
    repaint();
}

void OvniEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff06080c));
    if (cargado)
        return;

    auto r = getLocalBounds().withTrimmedBottom (48).reduced (40);
    g.setColour (juce::Colour (0xff8ec9ff));
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("OVNI DRUM EXTRACTOR", r.removeFromTop (60), juce::Justification::centred);

    g.setColour (juce::Colour (0xffe6edf7));
    g.setFont (juce::FontOptions (16.0f));
    g.drawFittedText (mensaje + "\n\n(la primera vez tarda unos segundos)",
                      r.removeFromTop (120), juce::Justification::centred, 4);

    g.setColour (juce::Colour (0xff8c9bb3));
    g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText ("Pads cargados en el sampler: " + juce::String (proc.padsCargados()),
                      r.removeFromTop (30), juce::Justification::centred, 1);
}

void OvniEditor::resized()
{
    auto r = getLocalBounds();
    barra.setBounds (r.removeFromBottom (48));
    web->setBounds (r);
}
