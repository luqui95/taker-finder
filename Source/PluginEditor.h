#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "UI/TakerLookAndFeel.h"
#include "UI/FilterBarComponent.h"
#include "UI/SampleRowComponent.h"
#include "UI/TransportFooterComponent.h"
#include "UI/CredentialsDialogComponent.h"
#include <vector>

class TakerFinderAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                            public juce::DragAndDropContainer,
                                            private juce::ListBoxModel,
                                            private juce::Timer
{
public:
    explicit TakerFinderAudioProcessorEditor(TakerFinderAudioProcessor&);
    ~TakerFinderAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // juce::ListBoxModel
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    juce::Component* refreshComponentForRow(int rowNumber, bool isRowSelected, juce::Component* existingComponentToUpdate) override;

    // juce::Timer
    void timerCallback() override;

    void requestSearch(bool immediate);
    void executeSearch();
    void playSampleAtRow(int rowIndex);
    void downloadSampleAtRow(int rowIndex);
    void chooseCacheDirectory();
    void openCacheDirectory();
    void generateDiagnosticWav();
    void openCredentialsDialog();

    TakerFinderAudioProcessor& audioProcessor;
    taker::TakerLookAndFeel lookAndFeel;

    taker::FilterBarComponent filterBar;
    juce::ListBox sampleListBox { "SampleList", this };
    taker::TransportFooterComponent transportFooter;
    taker::CredentialsDialogComponent credentialsDialog;

    std::vector<taker::SampleItem> results;
    int selectedRow = -1;
    int pendingSearchTicks = -1;
    bool isSearching = false;
    juce::String activePreviewItemId;
    juce::String statusBannerText;
    juce::String emptyStateText;
    std::shared_ptr<juce::FileChooser> activeFileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TakerFinderAudioProcessorEditor)
};
