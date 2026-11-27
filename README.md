# OVNI Drum Extractor (VST3 / AU)

Plugin VST3 para FL Studio. La ventana es la misma interfaz de la app y la IA
la hace el motor en Python (ovni_servidor.py).

- Pad 1 del banco A = nota C3 (36) en FL. Pad 2 = C#3, etc.
- Los golpes suenan completos aunque la nota en el Piano Roll sea corta (one-shot).

GitHub compila el plugin solo cada vez que subes cambios: pestaña **Actions** →
último run → **Artifacts** → `OVNI-Drum-Extractor-Windows` o `OVNI-Drum-Extractor-Mac`.

## Arrastrar al DAW (FL Studio y Ableton)

Barra de abajo del plugin:
- **1 a 12**: el sonido de cada pad (con sus efectos), con su nombre.
- **MIDI**: el patrón del SEQ (pad 1 = C3/36 en FL).
- **LOOP**: el patrón ya tocado con todos los efectos (reverb, delay, filtro, master), en WAV, listo para Ableton.
