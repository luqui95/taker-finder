#include "HttpClient.h"

namespace taker
{

juce::String HttpClient::defaultUserAgentHeaders()
{
    return "User-Agent: TakerFinder/0.2.0 (JUCE VST3)\r\nAccept: application/json\r\n";
}

HttpJsonResponse HttpClient::getJson(const juce::URL& url,
                                     const juce::String& extraHeaders,
                                     int timeoutMs)
{
    HttpJsonResponse response;
    int statusCode = 0;

    const juce::String headers = defaultUserAgentHeaders() + extraHeaders;
    const auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
        .withHttpRequestCmd("GET")
        .withExtraHeaders(headers)
        .withConnectionTimeoutMs(timeoutMs)
        .withNumRedirectsToFollow(5)
        .withStatusCode(&statusCode);

    std::unique_ptr<juce::InputStream> stream(url.createInputStream(options));
    response.statusCode = statusCode;

    if (stream == nullptr)
    {
        response.errorMessage = "Sin conexion o servidor inaccesible (" + url.getDomain() + ")";
        return response;
    }

    response.body = stream->readEntireStreamAsString();

    if (statusCode >= 400)
    {
        response.errorMessage = "Error HTTP " + juce::String(statusCode) + " desde " + url.getDomain();
        return response;
    }

    const auto parsed = juce::JSON::parse(response.body);
    if (parsed.isVoid())
    {
        response.errorMessage = "Respuesta JSON invalida desde " + url.getDomain();
        return response;
    }

    response.json = parsed;
    response.ok = true;
    return response;
}

juce::Result HttpClient::downloadToFile(const juce::URL& url,
                                        const juce::File& destFile,
                                        const juce::String& extraHeaders,
                                        int timeoutMs)
{
    if (destFile.existsAsFile() && destFile.getSize() > 0)
        return juce::Result::ok();

    const auto parent = destFile.getParentDirectory();
    if (!parent.exists() && !parent.createDirectory())
        return juce::Result::fail("No se pudo crear carpeta destino: " + parent.getFullPathName());

    int statusCode = 0;
    const juce::String headers = "User-Agent: TakerFinder/0.2.0 (JUCE VST3)\r\n" + extraHeaders;
    const auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
        .withHttpRequestCmd("GET")
        .withExtraHeaders(headers)
        .withConnectionTimeoutMs(timeoutMs)
        .withNumRedirectsToFollow(5)
        .withStatusCode(&statusCode);

    std::unique_ptr<juce::InputStream> stream(url.createInputStream(options));
    if (stream == nullptr)
        return juce::Result::fail("No se pudo conectar para descargar desde " + url.getDomain());

    if (statusCode >= 400)
        return juce::Result::fail("Error HTTP " + juce::String(statusCode) + " al descargar archivo");

    const auto tempFile = destFile.getSiblingFile(destFile.getFileName() + ".part");
    if (tempFile.existsAsFile())
        tempFile.deleteFile();

    {
        juce::FileOutputStream outStream(tempFile);
        if (!outStream.openedOk())
            return juce::Result::fail("No se pudo abrir archivo temporal para escritura");

        constexpr int bufferSize = 16384;
        juce::HeapBlock<char> buffer(bufferSize);
        juce::int64 totalWritten = 0;

        while (!stream->isExhausted())
        {
            const int bytesRead = stream->read(buffer.getData(), bufferSize);
            if (bytesRead <= 0)
                break;

            if (!outStream.write(buffer.getData(), static_cast<size_t>(bytesRead)))
            {
                outStream.flush();
                tempFile.deleteFile();
                return juce::Result::fail("Error de escritura en disco");
            }
            totalWritten += bytesRead;
        }

        outStream.flush();
        if (totalWritten <= 0)
        {
            tempFile.deleteFile();
            return juce::Result::fail("El archivo descargado esta vacio");
        }
    }

    if (!tempFile.moveFileTo(destFile))
    {
        tempFile.deleteFile();
        return juce::Result::fail("No se pudo mover el archivo descargado a cache");
    }

    return juce::Result::ok();
}

} // namespace taker
