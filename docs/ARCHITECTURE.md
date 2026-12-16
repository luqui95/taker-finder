# Arquitectura Técnica — TAKER FINDER

## 1. Visión general
**TAKER FINDER** es un plugin VST3 nativo desarrollado en **C++20**, **CMake** y **JUCE 8 (licencia gratuita Starter)**, pensado para integrarse con **FL Studio** en Windows permitiendo explorar, filtrar, preescuchar y arrastrar archivos de audio reales al Playlist.

## 2. Capas del sistema

```text
+-------------------------------------------------------------------+
|                             UI Layer                              |
|  PluginEditor (DragAndDropContainer + Timer)                      |
|   ├── FilterBarComponent (Search, Key, BPM, Instrument, Category) |
|   ├── SampleList (ListBox + SampleRowComponent + Drag Handle)     |
|   └── TransportFooterComponent (Play/Stop, Loop, Progress, Vol)   |
+-------------------------------------------------------------------+
                                  |
                                  v
+-------------------------------------------------------------------+
|                        Processor & Audio                          |
|  TakerFinderAudioProcessor (AudioProcessor)                       |
|   ├── PreviewPlayer (AudioFormatManager + AudioTransportSource)   |
|   └── AudioAnalyzer (IAudioAnalyzer - interfaz para BPM/Key)      |
+-------------------------------------------------------------------+
                                  |
                                  v
+-------------------------------------------------------------------+
|                         Core / Providers                          |
|  ISampleSource                                                    |
|   ├── LocalCacheSource (escaneo de caché local + test WAV real)   |
|   └── LoopermanSource (conector conforme a Términos de Uso)       |
+-------------------------------------------------------------------+
```

## 3. Módulos principales

### Core (`Source/Core/`)
- `SampleItem.h`: Modelo único de sample (`id`, `title`, `author`, `sourceName`, `bpm`, `musicalKey`, `instrument`, `category`, `durationSeconds`, `localFile`, `sourceUrl`, `isCached`, `analysisStatus`).
- `SearchFilter.h`: Parámetros de filtrado (texto, tonalidad, rango BPM, instrumento, categoría).
- `SampleSource.h`: Interfaz polimórfica `ISampleSource` para desacoplar la UI de los proveedores.
- `LocalCacheSource`: Indexa archivos reales en disco (`.wav`, `.aif`, `.aiff`, `.flac`, `.ogg`, `.mp3`) dentro de la carpeta de caché (`Documents/TakerFinder/Samples` o la carpeta elegida por el usuario). Incluye creación bajo demanda de un archivo `.wav` diagnóstico real para probar preescucha y Drag & Drop en FL Studio sin inventar resultados remotos.
- `LoopermanSource`: Implementa el contrato de proveedor dejando explícito que Looperman no ofrece una API pública oficial y que no se realiza scraping automatizado contrario a sus Términos de Uso. Queda preparado para integrarse únicamente con feeds oficiales autorizados o flujos asistidos por el usuario.

### Audio (`Source/Audio/`)
- `PreviewPlayer`: Motor de reproducción no bloqueante basado en `juce::AudioTransportSource` y `juce::AudioFormatReaderSource`. Se mezcla directamente en `processBlock()` del plugin VST3 (y funciona también en modo Standalone).
- `AudioAnalyzer.h`: Interfaz `IAudioAnalyzer` lista para incorporar en futuras iteraciones detección offline de BPM (onset/autocorrelación) y tonalidad (cromagrama vía `juce::dsp::FFT`) en un hilo en segundo plano (`juce::ThreadPool`), sin afectar el hilo de audio en tiempo real.

### UI & Drag & Drop (`Source/UI/`)
- `TakerLookAndFeel`: Paleta oscura profesional (negro `#0B0B0D` / `#141419`, blanco `#F5F5F7`, rojo `#E5192B`).
- `SampleRowComponent`: Fila estilo Splice con botón de reproducción, metadatos reales y un control dedicado de arrastre (`DRAG`).
- Mecanismo hacia FL Studio: `PluginEditor` hereda de `juce::DragAndDropContainer`. Al arrastrar desde `SampleRowComponent`, si `item.localFile.existsAsFile()` es verdadero, se invoca `juce::DragAndDropContainer::performExternalDragDropOfFiles({ item.localFile.getFullPathName() }, false, this, ...)` lo que ejecuta OLE `DoDragDrop` (`CF_HDROP`) nativo en Windows para soltar el archivo directamente en el Playlist de FL Studio como copia (`canMoveFiles = false`).

## 4. Compilación gratuita en la nube
La compilación está configurada en `.github/workflows/build-windows-vst3.yml` usando `windows-latest` en GitHub Actions (gratuito para repositorios públicos y con cuota mensual gratuita para privados), generando los artefactos:
- `TakerFinder-Windows-VST3` (`TAKER FINDER.vst3`)
- `TakerFinder-Windows-Standalone` (`TAKER FINDER.exe`)
