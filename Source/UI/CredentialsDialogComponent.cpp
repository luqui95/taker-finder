#include "CredentialsDialogComponent.h"
#include "TakerLookAndFeel.h"

namespace taker
{

CredentialsDialogComponent::CredentialsDialogComponent()
{
    freesoundKeyEditor.setTextToShowWhenEmpty("Pega tu Freesound API Key (client secret / token)", palette::textMuted);
    freesoundKeyEditor.setPasswordCharacter('*');
    addAndMakeVisible(freesoundKeyEditor);

    freesoundOAuthEditor.setTextToShowWhenEmpty("Opcional: Bearer Token OAuth2 (solo para originales WAV/FLAC)", palette::textMuted);
    freesoundOAuthEditor.setPasswordCharacter('*');
    addAndMakeVisible(freesoundOAuthEditor);

    openFreesoundPortalBtn.setTooltip("Abre https://freesound.org/apiv2/apply/ en tu navegador");
    openFreesoundPortalBtn.onClick = []
    {
        juce::URL("https://freesound.org/apiv2/apply/").launchInDefaultBrowser();
    };
    addAndMakeVisible(openFreesoundPortalBtn);

    saveBtn.setToggleState(true, juce::dontSendNotification);
    saveBtn.onClick = [this]
    {
        SourceCredentials creds;
        creds.freesoundApiKey = freesoundKeyEditor.getText().trim();
        creds.freesoundOAuthToken = freesoundOAuthEditor.getText().trim();
        if (onSave)
            onSave(creds);
    };
    addAndMakeVisible(saveBtn);

    cancelBtn.onClick = [this]
    {
        if (onCancel)
            onCancel();
    };
    addAndMakeVisible(cancelBtn);
}

void CredentialsDialogComponent::loadFrom(const SourceCredentials& creds)
{
    freesoundKeyEditor.setText(creds.freesoundApiKey, juce::dontSendNotification);
    freesoundOAuthEditor.setText(creds.freesoundOAuthToken, juce::dontSendNotification);
}

void CredentialsDialogComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xCC060608));

    auto card = getLocalBounds().withSizeKeepingCentre(560, 310).toFloat();
    g.setColour(palette::bgPanel);
    g.fillRoundedRectangle(card, 10.0f);
    g.setColour(palette::accentRed);
    g.drawRoundedRectangle(card, 10.0f, 1.4f);

    auto area = card.toNearestInt().reduced(20);
    g.setFont(juce::FontOptions().withHeight(17.0f).withStyle("Bold"));
    g.setColour(palette::textPrimary);
    g.drawText("Credenciales de APIs Oficiales", area.removeFromTop(26), juce::Justification::centredLeft, false);

    area.removeFromTop(6);
    g.setFont(juce::FontOptions().withHeight(12.0f));
    g.setColour(palette::textSecondary);
    g.drawFittedText(
        "Openverse, Wikimedia Commons e Internet Archive funcionan sin API Key.\n"
        "Freesound APIv2 ofrece filtros nativos de BPM y Key con una API Key gratuita.\n"
        "Sin OAuth2 descargara la preview oficial HQ MP3; con OAuth2 descarga el archivo original.",
        area.removeFromTop(54),
        juce::Justification::topLeft,
        4);

    area.removeFromTop(10);
    g.setFont(juce::FontOptions().withHeight(12.0f).withStyle("Bold"));
    g.setColour(palette::textPrimary);
    g.drawText("Freesound API Key (requerida para Freesound):", area.removeFromTop(18), juce::Justification::centredLeft, false);

    area.removeFromTop(42);
    g.drawText("Freesound OAuth2 Access Token (opcional):", area.removeFromTop(18), juce::Justification::centredLeft, false);
}

void CredentialsDialogComponent::resized()
{
    auto card = getLocalBounds().withSizeKeepingCentre(560, 310).reduced(20);
    card.removeFromTop(118);

    freesoundKeyEditor.setBounds(card.removeFromTop(30));
    card.removeFromTop(30);
    freesoundOAuthEditor.setBounds(card.removeFromTop(30));

    auto btnRow = getLocalBounds().withSizeKeepingCentre(560, 310).reduced(20).removeFromBottom(32);
    openFreesoundPortalBtn.setBounds(btnRow.removeFromLeft(155));
    saveBtn.setBounds(btnRow.removeFromRight(96));
    btnRow.removeFromRight(8);
    cancelBtn.setBounds(btnRow.removeFromRight(90));
}

} // namespace taker
