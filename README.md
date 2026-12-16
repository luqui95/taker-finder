# TAKER FINDER (VST3 Generator)

Plugin VST3 nativo (**Instrument / Generator** para Channel Rack de FL Studio) en C++20 y JUCE 8 (licencia gratuita Starter) para buscar, preescuchar, descargar y arrastrar samples reales al Playlist de FL Studio.

## Fuentes integradas
- **Openverse Audio API** (`api.openverse.org/v1/audio/`) — activa sin API Key.
- **Wikimedia Commons API** (`commons.wikimedia.org/w/api.php`) — activa sin API Key.
- **Internet Archive Audio API** (`archive.org`) — activa sin API Key.
- **Freesound API v2** (`freesound.org/apiv2`) — con filtros nativos de BPM y Key al configurar tu API Key gratuita en el botón **API Keys** del plugin.
- **Local Cache** (`Documentos\TakerFinder\Samples` o carpeta personalizada) — indexa tus archivos descargados y locales sin duplicados.
- **Looperman** — marcado como no disponible para consulta directa porque no ofrece API pública oficial y no se realiza scraping.

## Cómo activar Freesound (opcional, gratuito)
1. Creá una aplicación gratuita en `https://freesound.org/apiv2/apply/` para obtener tu **API Key**.
2. En el plugin, abrí **API Keys**, pegá la clave y guardá (se almacena en `%APPDATA%\TakerFinder\credentials.json`).
3. Para descargar archivos originales sin compresión en lugar de HQ MP3, podés añadir también un **OAuth2 Access Token**.

## Compilación en la nube (GitHub Actions)
1. Subí los cambios a `main` en GitHub.
2. En la pestaña **Actions**, el workflow **Build Windows VST3** (`windows-2022`, VS 2022 x64) genera los artefactos:
   - **`TakerFinder-Windows-VST3`** (`TAKER FINDER.vst3`)
   - **`TakerFinder-Windows-Standalone`** (`TAKER FINDER.exe`)
3. Copiá `TAKER FINDER.vst3` en `C:\Program Files\Common Files\VST3\`.
4. En **FL Studio → Options → Manage plugins**, activá **Verify plugins** + **Rescan previously verified plugins** y escaneá para verlo como **Synth / Generator** en el Channel Rack.
