#pragma once

#include <juce_core/juce_core.h>

namespace taker
{

struct HttpJsonResponse
{
    bool ok = false;
    int statusCode = 0;
    juce::String body;
    juce::var json;
    juce::String errorMessage;
};

class HttpClient
{
public:
    static HttpJsonResponse getJson(const juce::URL& url,
                                    const juce::String& extraHeaders = {},
                                    int timeoutMs = 10000);

    static juce::Result downloadToFile(const juce::URL& url,
                                       const juce::File& destFile,
                                       const juce::String& extraHeaders = {},
                                       int timeoutMs = 25000);

    static juce::String defaultUserAgentHeaders();
};

} // namespace taker
