#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Core/SourceCredentials.h"
#include <functional>

namespace taker
{

class CredentialsDialogComponent final : public juce::Component
{
public:
    CredentialsDialogComponent();

    void loadFrom(const SourceCredentials& creds);

    void paint(juce::Graphics& g) override;
    void resized() override;

    std::function<void(const SourceCredentials&)> onSave;
    std::function<void()> onCancel;

private:
    juce::TextEditor freesoundKeyEditor;
    juce::TextEditor freesoundOAuthEditor;
    juce::TextButton openFreesoundPortalBtn { "Solicitar API Key" };
    juce::TextButton saveBtn { "Guardar" };
    juce::TextButton cancelBtn { "Cerrar" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CredentialsDialogComponent)
};

} // namespace taker
