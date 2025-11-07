#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Source/PluginEditor.h"
#include "Source/PluginProcessor.h"

class UIPreviewWindow : public juce::DocumentWindow
{
public:
    UIPreviewWindow() : DocumentWindow("UI Preview", juce::Colours::black, DocumentWindow::allButtons)
    {
        processor = std::make_unique<MoogVSTAudioProcessor>();
        editor = std::make_unique<MoogVSTAudioProcessorEditor>(*processor);
        
        setContentNonOwned(editor.get(), true);
        setResizable(false, false);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }
    
    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
    
private:
    std::unique_ptr<MoogVSTAudioProcessor> processor;
    std::unique_ptr<MoogVSTAudioProcessorEditor> editor;
};

class UIPreviewApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "UI Preview"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    
    void initialise(const juce::String&) override
    {
        mainWindow = std::make_unique<UIPreviewWindow>();
    }
    
    void shutdown() override
    {
        mainWindow = nullptr;
    }
    
private:
    std::unique_ptr<UIPreviewWindow> mainWindow;
};

START_JUCE_APPLICATION(UIPreviewApplication)
