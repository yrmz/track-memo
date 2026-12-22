#pragma once

#include "PluginProcessor.h"

// Text editor that leaves edit mode on Escape, returning keyboard
// shortcuts to the host (Logic key commands such as < > and Space).
class EscapeTextEditor final : public juce::TextEditor
{
public:
    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey)
        {
            juce::Component::unfocusAllComponents();
            return true;
        }
        return juce::TextEditor::keyPressed(key);
    }
};

class TrackMemoEditor final : public juce::AudioProcessorEditor,
                              private juce::Timer,
                              private juce::TextEditor::Listener
{
public:
    explicit TrackMemoEditor(TrackMemoProcessor&);
    ~TrackMemoEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // Never consume keys at the editor level: unhandled keys should
    // reach Logic's key commands.
    bool keyPressed(const juce::KeyPress&) override { return false; }

private:
    void timerCallback() override;
    void textEditorTextChanged(juce::TextEditor&) override;

    void rebuildList();
    void loadSelectedIntoPanel();
    void applyPanelToSelected();
    Memo* selectedMemo();
    void sortMemos();

    TrackMemoProcessor& processor;

    juce::Label currentBarLabel;
    juce::ToggleButton hideDoneToggle { juce::String::fromUTF8(u8"doneを隠す") };
    juce::TextButton addButton { juce::String::fromUTF8(u8"+ メモ追加") };

    juce::Viewport listViewport;
    juce::Component listContent;

    // Edit panel
    EscapeTextEditor bodyEditor;
    EscapeTextEditor startEditor;
    EscapeTextEditor endEditor;
    juce::ComboBox tagCombo;
    juce::ToggleButton doneToggle { "done" };
    juce::TextButton deleteButton { juce::String::fromUTF8(u8"削除") };
    juce::Label editHintLabel;

    juce::int64 selectedId = 0;
    int lastShownBar = -1;
    bool loadingPanel = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackMemoEditor)
};
