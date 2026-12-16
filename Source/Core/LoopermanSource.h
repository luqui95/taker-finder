#pragma once

#include "SampleSource.h"

namespace taker
{

/**
 * Conector para Looperman disenado bajo estricto cumplimiento de sus Terminos de Uso.
 * Looperman no dispone de una API publica oficial y no se realiza scraping automatizado.
 * Este modulo queda preparado para conectarse unicamente a feeds/APIs autorizados
 * o a una carpeta local sincronizada manualmente por el usuario.
 */
class LoopermanSource final : public ISampleSource
{
public:
    juce::String getName() const override;
    SourceStatus getStatus() const override;
    std::vector<SampleItem> search(const SearchFilter& filter) override;
};

} // namespace taker
