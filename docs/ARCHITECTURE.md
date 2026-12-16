# Arquitectura Técnica — TAKER FINDER

## 1. Visión general
**TAKER FINDER** es un plugin VST3 nativo de tipo **Instrument / Generator** desarrollado en **C++20**, **CMake** y **JUCE 8 (licencia gratuita Starter)** para abrirse desde el **Channel Rack de FL Studio**, buscar samples en múltiples bibliotecas legales, preescuchar antes de descargar, guardar en caché local y arrastrar archivos reales al Playlist.

## 2. Capas del sistema

```text
+-----------------------------------------------------------------------+
|                               UI Layer                                |
|  PluginEditor (DragAndDropContainer + Timer)                          |
|   ├── FilterBarComponent (Texto, Fuente, Tipo, Key, BPM, Inst, Estilo)|
|   ├── SampleList (ListBox + SampleRowComponent: Play / Descargar / FL)|
|   ├── TransportFooterComponent (Play/Pause, Loop, Progreso, Volumen)  |
|   └── CredentialsDialogComponent (API Key / OAuth2 de Freesound)      |
+-----------------------------------------------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
|                       Processor, Network & Audio                      |
|  TakerFinderAudioProcessor (Generator VST3 solo salida estereo)       |
|   ├── ThreadPool (busquedas, previews temporales y descargas)         |
|   ├── HttpClient (juce::URL + WinINet HTTPS nativo en Windows)        |
|   ├── PreviewPlayer (AudioFormatManager + AudioTransportSource)       |
|   └── AudioAnalyzer (IAudioAnalyzer - interfaz futura BPM/Key)        |
+-----------------------------------------------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
|                           Core / Providers                            |
|  ISampleSource                                                        |
|   ├── LocalCacheSource (cache local sin duplicados + Test WAV)        |
|   ├── OpenverseSource (api.openverse.org/v1/audio - sin API Key)      |
|   ├── FreesoundSource (freesound.org/apiv2 - API Key / OAuth2 opc.)   |
|   ├── WikimediaCommonsSource (commons.wikimedia.org/w/api.php)        |
|   ├── InternetArchiveSource (archive.org/advancedsearch + metadata)   |
|   └── LoopermanSource (informativo; sin API oficial ni scraping)      |
+-----------------------------------------------------------------------+
```

## 3. Credenciales y licencias
- **Openverse**, **Wikimedia Commons** e **Internet Archive** funcionan sin API Key.
- **Freesound APIv2** requiere una API Key gratuita (`https://freesound.org/apiv2/apply/`):
  - Se guarda en `%APPDATA%\TakerFinder\credentials.json` (o variables `TAKER_FREESOUND_API_KEY` / `TAKER_FREESOUND_OAUTH_TOKEN`) desde el botón **API Keys** dentro del plugin.
  - Con API Key: búsqueda con filtros nativos de BPM (`bpm:[min TO max]`) y Key (`tonality:"..."`), preview y descarga oficial HQ MP3 (`preview-hq-mp3`).
  - Con OAuth2 Token opcional: descarga del archivo maestro original (`/apiv2/sounds/<id>/download/`).
- Cada fila muestra explícitamente la **fuente** y la **licencia** devuelta por la API (`CC0`, `CC-BY`, `CC-BY-SA`, etc.). Los campos sin metadatos reales permanecen como `--` o `0` (nunca inventados).

## 4. Preescucha, caché sin duplicados y Drag & Drop
- **Preescucha antes de descargar**: descarga temporalmente el audio en `%TEMP%\TakerFinder_Preview\`, limpiando automáticamente el archivo temporal anterior y toda la carpeta al cerrar el plugin.
- **Descarga a biblioteca local**: guarda el archivo una sola vez en `<CacheDir>\<Fuente>\<Titulo>_<ID>.<ext>`. Si el archivo ya existe en disco, el resultado online aparece automáticamente marcado como **`DRAG -> FL`** sin volver a descargarlo.
- **Drag & Drop a FL Studio**: `performExternalDragDropOfFiles({ localFile }, false, this, ...)` realiza `DoDragDrop` (`CF_HDROP`) nativo en Windows como copia (`canMoveFiles = false`).
