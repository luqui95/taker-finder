#include "LoopermanSource.h"

namespace taker
{

juce::String LoopermanSource::getName() const
{
    return "Looperman";
}

SourceStatus LoopermanSource::getStatus() const
{
    return {
        false,
        false,
        getName(),
        "Looperman no ofrece API publica oficial; scraping deshabilitado por Terminos de Uso. "
        "Usa la Cache Local para preescuchar y arrastrar tus archivos descargados manualmente."
    };
}

std::vector<SampleItem> LoopermanSource::search(const SearchFilter& filter)
{
    juce::ignoreUnused(filter);
    // Sin API oficial autorizada, no se inventan resultados ni se realiza scraping.
    return {};
}

} // namespace taker
