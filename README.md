# TAKER FINDER (VST3)

Plugin VST3 nativo en C++20 y JUCE 8 (licencia gratuita Starter) diseñado para buscar, preescuchar y arrastrar samples de audio reales al Playlist de FL Studio.

## Características actuales (Hito 1)
- Proyecto **CMake + JUCE 8.0.12** real (`VST3` y `Standalone`).
- Estética oscura moderna **negro / rojo / blanco** inspirada en Splice Sounds.
- Filtros por **texto**, **tonalidad (Key)**, **rango de BPM**, **instrumento** y **categoría**.
- **Preescucha de audio** integrada en la salida estéreo del plugin VST3 (`AudioTransportSource`).
- **Caché local real** en `Documentos/TakerFinder/Samples` (o cualquier carpeta que selecciones).
- **Drag & Drop nativo de archivos reales** hacia el Playlist de FL Studio (`performExternalDragDropOfFiles`).
- Generador de archivo `.wav` diagnóstico real para probar audio y Drag & Drop sin simular resultados falsos.
- Conector **Looperman** conforme a Términos de Uso (sin scraping no autorizado ni resultados inventados).
- Arquitectura preparada para análisis automático de BPM y Key (`Source/Audio/AudioAnalyzer.h`).

## Compilación sin instalar herramientas en tu PC (GitHub Actions)
1. Subí este proyecto a un repositorio en GitHub (por ejemplo desde la interfaz web de GitHub o GitHub Desktop).
2. Abrí la pestaña **Actions** del repositorio.
3. Ejecutá el workflow **Build Windows VST3** (se ejecuta automáticamente en cada `push` a `main`/`master` o manualmente con **Run workflow**).
4. Al finalizar, descargá el artefacto **TakerFinder-Windows-VST3**.
5. Descomprimí `TAKER FINDER.vst3` en `C:\Program Files\Common Files\VST3\` y reescaneá plugins en **FL Studio**.
