#include "PluginEditor.h"

namespace
{
juce::Colour tagColour(const juce::String& tag)
{
    if (tag == juce::String::fromUTF8(u8"要修正"))   return juce::Colour(0xffb8860b);
    if (tag == juce::String::fromUTF8(u8"アイデア")) return juce::Colour(0xff2a6fb5);
    if (tag == juce::String::fromUTF8(u8"確認待ち")) return juce::Colour(0xff7a4fa3);
    return juce::Colour(0xff5a5a5a);
}

const juce::StringArray& tagNames()
{
    static const juce::StringArray names { juce::String::fromUTF8(u8"要修正"), juce::String::fromUTF8(u8"アイデア"), juce::String::fromUTF8(u8"確認待ち"), juce::String::fromUTF8(u8"その他") };
    return names;
}

// One memo card in the list.
class MemoRow final : public juce::Component
{
public:
    MemoRow(const Memo& memo, bool isCurrent, bool isSelected,
            std::function<void()> onSelect, std::function<void(bool)> onDone)
        : memoCopy(memo), current(isCurrent), selected(isSelected),
          selectCallback(std::move(onSelect))
    {
        doneBox.setToggleState(memo.done, juce::dontSendNotification);
        doneBox.setWantsKeyboardFocus(false);
        doneBox.onClick = [this, onDone] { onDone(doneBox.getToggleState()); };
        addAndMakeVisible(doneBox);
        setWantsKeyboardFocus(false);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(1.0f);
        const bool done = memoCopy.done;

        g.setColour(selected ? juce::Colour(0xff2e2e33) : juce::Colour(0xff26262b));
        g.fillRoundedRectangle(bounds, 8.0f);

        if (current && ! done)
        {
            g.setColour(juce::Colour(0xffffb300));
            g.drawRoundedRectangle(bounds, 8.0f, 2.0f);
        }
        else if (selected)
        {
            g.setColour(juce::Colour(0xff6a6a72));
            g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
        }

        auto area = getLocalBounds().reduced(10, 6);
        area.removeFromRight(28); // checkbox space

        // Bar range badge
        auto badge = area.removeFromLeft(64).withHeight(22);
        g.setColour(juce::Colour(0xff3a3a40));
        g.fillRoundedRectangle(badge.toFloat(), 5.0f);
        g.setColour(done ? juce::Colours::grey : juce::Colours::white);
        g.setFont(juce::FontOptions(13.0f));
        g.drawText(juce::String(memoCopy.startBar) + "-" + juce::String(memoCopy.endBar),
                   badge, juce::Justification::centred);

        area.removeFromLeft(8);

        // Tag pill
        const auto tagText = memoCopy.tag.isNotEmpty() ? memoCopy.tag : juce::String(juce::String::fromUTF8(u8"その他"));
        auto pill = area.removeFromLeft(58).withHeight(22);
        g.setColour(done ? juce::Colour(0xff44444a) : tagColour(tagText));
        g.fillRoundedRectangle(pill.toFloat(), 5.0f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(tagText, pill, juce::Justification::centred);

        area.removeFromLeft(8);

        // Body is the memo itself (no separate title).
        g.setColour(done ? juce::Colour(0xff777780) : juce::Colours::white);
        g.setFont(juce::FontOptions(14.0f));
        g.drawFittedText(memoCopy.body.isNotEmpty() ? memoCopy.body
                                                    : juce::String::fromUTF8(u8"（メモなし）"),
                         area, juce::Justification::topLeft, 3);
    }

    void resized() override
    {
        doneBox.setBounds(getWidth() - 34, 8, 24, 24);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        if (selectCallback)
            selectCallback();
    }

private:
    Memo memoCopy;
    bool current = false;
    bool selected = false;
    juce::ToggleButton doneBox;
    std::function<void()> selectCallback;
};
} // namespace

TrackMemoEditor::TrackMemoEditor(TrackMemoProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    // The editor itself must not steal the keyboard: Logic key commands
    // (< > for bar movement, Space for play/stop) have to keep working
    // while this window is open.
    setWantsKeyboardFocus(false);

    currentBarLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    currentBarLabel.setWantsKeyboardFocus(false);
    addAndMakeVisible(currentBarLabel);

    hideDoneToggle.setWantsKeyboardFocus(false);
    hideDoneToggle.onClick = [this] { rebuildList(); };
    addAndMakeVisible(hideDoneToggle);

    addButton.setWantsKeyboardFocus(false);
    addButton.onClick = [this]
    {
        Memo memo;
        memo.id = processor.nextId++;
        memo.startBar = memo.endBar = processor.currentBar.load();
        memo.tag = juce::String::fromUTF8(u8"要修正");
        processor.memos.push_back(memo);
        sortMemos();
        selectedId = memo.id;
        rebuildList();
        loadSelectedIntoPanel();
        bodyEditor.grabKeyboardFocus();
    };
    addAndMakeVisible(addButton);

    listViewport.setViewedComponent(&listContent, false);
    listViewport.setWantsKeyboardFocus(false);
    addAndMakeVisible(listViewport);

    // Edit panel. Text editors take focus only when clicked into;
    // Escape (or clicking elsewhere) gives shortcuts back to Logic.
    bodyEditor.setMultiLine(true, true);
    bodyEditor.setReturnKeyStartsNewLine(true);
    bodyEditor.setTextToShowWhenEmpty(juce::String::fromUTF8(u8"本文（改行OK）"), juce::Colours::grey);
    startEditor.setInputRestrictions(4, "0123456789");
    endEditor.setInputRestrictions(4, "0123456789");

    for (auto* editor : { &bodyEditor, &startEditor, &endEditor })
    {
        editor->addListener(this);
        addAndMakeVisible(editor);
    }

    tagCombo.addItemList(tagNames(), 1);
    tagCombo.setWantsKeyboardFocus(false);
    tagCombo.onChange = [this] { applyPanelToSelected(); };
    addAndMakeVisible(tagCombo);

    doneToggle.setWantsKeyboardFocus(false);
    doneToggle.onClick = [this] { applyPanelToSelected(); };
    addAndMakeVisible(doneToggle);

    deleteButton.setWantsKeyboardFocus(false);
    deleteButton.onClick = [this]
    {
        auto& memos = processor.memos;
        memos.erase(std::remove_if(memos.begin(), memos.end(),
                                   [this](const Memo& m) { return m.id == selectedId; }),
                    memos.end());
        selectedId = 0;
        rebuildList();
        loadSelectedIntoPanel();
    };
    addAndMakeVisible(deleteButton);

    editHintLabel.setText(juce::String::fromUTF8(u8"編集中はEscで抜けるとLogicのショートカットに戻ります"),
                          juce::dontSendNotification);
    editHintLabel.setFont(juce::FontOptions(11.0f));
    editHintLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
    editHintLabel.setWantsKeyboardFocus(false);
    addAndMakeVisible(editHintLabel);

    setSize(720, 560);
    rebuildList();
    loadSelectedIntoPanel();
    startTimerHz(10);
}

TrackMemoEditor::~TrackMemoEditor()
{
    stopTimer();
}

void TrackMemoEditor::timerCallback()
{
    const int bar = processor.currentBar.load();
    if (bar != lastShownBar)
    {
        lastShownBar = bar;
        currentBarLabel.setText(juce::String::fromUTF8(u8"現在: ") + juce::String(bar) + juce::String::fromUTF8(u8"小節目"),
                                juce::dontSendNotification);
        rebuildList(); // refresh current-memo highlight
    }
}

void TrackMemoEditor::textEditorTextChanged(juce::TextEditor&)
{
    applyPanelToSelected();
}

Memo* TrackMemoEditor::selectedMemo()
{
    for (auto& memo : processor.memos)
        if (memo.id == selectedId)
            return &memo;
    return nullptr;
}

void TrackMemoEditor::sortMemos()
{
    std::sort(processor.memos.begin(), processor.memos.end(),
              [](const Memo& a, const Memo& b)
              {
                  if (a.startBar != b.startBar) return a.startBar < b.startBar;
                  return a.id < b.id;
              });
}

void TrackMemoEditor::rebuildList()
{
    listContent.removeAllChildren();

    const int bar = processor.currentBar.load();
    const bool hideDone = hideDoneToggle.getToggleState();
    const int rowHeight = 64;
    int y = 0;

    for (const auto& memo : processor.memos)
    {
        if (hideDone && memo.done)
            continue;

        const bool isCurrent = bar >= memo.startBar && bar <= memo.endBar;
        const auto id = memo.id;
        auto* row = new MemoRow(
            memo, isCurrent, id == selectedId,
            [this, id]
            {
                selectedId = id;
                rebuildList();
                loadSelectedIntoPanel();
            },
            [this, id](bool done)
            {
                for (auto& m : processor.memos)
                    if (m.id == id)
                        m.done = done;
                rebuildList();
                if (id == selectedId)
                    loadSelectedIntoPanel();
            });
        row->setBounds(0, y, listViewport.getWidth() - 14, rowHeight - 6);
        listContent.addAndMakeVisible(row);
        y += rowHeight;
    }

    listContent.setSize(listViewport.getWidth() - 14, juce::jmax(y, 10));
}

void TrackMemoEditor::loadSelectedIntoPanel()
{
    loadingPanel = true;
    if (auto* memo = selectedMemo())
    {
        bodyEditor.setText(memo->body, false);
        startEditor.setText(juce::String(memo->startBar), false);
        endEditor.setText(juce::String(memo->endBar), false);
        const int tagIndex = tagNames().indexOf(memo->tag);
        tagCombo.setSelectedItemIndex(tagIndex >= 0 ? tagIndex : 3,
                                      juce::dontSendNotification);
        doneToggle.setToggleState(memo->done, juce::dontSendNotification);
    }
    else
    {
        bodyEditor.clear();
        startEditor.clear();
        endEditor.clear();
        doneToggle.setToggleState(false, juce::dontSendNotification);
    }
    loadingPanel = false;
}

void TrackMemoEditor::applyPanelToSelected()
{
    if (loadingPanel)
        return;

    auto* memo = selectedMemo();
    if (memo == nullptr)
        return;

    memo->body = bodyEditor.getText();
    memo->startBar = juce::jmax(1, startEditor.getText().getIntValue());
    memo->endBar = juce::jmax(memo->startBar, endEditor.getText().getIntValue());
    memo->tag = tagCombo.getText();
    memo->done = doneToggle.getToggleState();

    sortMemos();
    rebuildList();
}

void TrackMemoEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1c1c20));

    // Minimap strip: memo bands across the song, playhead line.
    auto strip = getLocalBounds().reduced(12, 0).withY(52).withHeight(22);
    g.setColour(juce::Colour(0xff26262b));
    g.fillRoundedRectangle(strip.toFloat(), 5.0f);

    int maxBar = juce::jmax(32, processor.currentBar.load());
    for (const auto& memo : processor.memos)
        maxBar = juce::jmax(maxBar, memo.endBar);

    auto xForBar = [&](int bar)
    {
        return strip.getX() + (int) ((double) (bar - 1) / (double) maxBar
                                     * (double) strip.getWidth());
    };

    for (const auto& memo : processor.memos)
    {
        const int x1 = xForBar(memo.startBar);
        const int x2 = juce::jmax(x1 + 3, xForBar(memo.endBar + 1));
        g.setColour(memo.done ? juce::Colour(0xff44444a) : tagColour(memo.tag));
        g.fillRoundedRectangle((float) x1, (float) strip.getY() + 4.0f,
                               (float) (x2 - x1), (float) strip.getHeight() - 8.0f, 3.0f);
    }

    const int px = xForBar(processor.currentBar.load());
    g.setColour(juce::Colour(0xffffb300));
    g.fillRect(px, strip.getY(), 2, strip.getHeight());
}

void TrackMemoEditor::resized()
{
    auto area = getLocalBounds().reduced(12);

    auto header = area.removeFromTop(36);
    currentBarLabel.setBounds(header.removeFromLeft(180));
    addButton.setBounds(header.removeFromRight(120));
    header.removeFromRight(10);
    hideDoneToggle.setBounds(header.removeFromRight(110));

    area.removeFromTop(30); // minimap strip (painted)

    auto panel = area.removeFromBottom(168);
    listViewport.setBounds(area);
    rebuildList();

    auto panelRow1 = panel.removeFromTop(30);
    startEditor.setBounds(panelRow1.removeFromLeft(56));
    panelRow1.removeFromLeft(4);
    endEditor.setBounds(panelRow1.removeFromLeft(56));
    panelRow1.removeFromLeft(8);
    tagCombo.setBounds(panelRow1.removeFromLeft(110));
    panelRow1.removeFromLeft(8);
    doneToggle.setBounds(panelRow1.removeFromLeft(70));
    deleteButton.setBounds(panelRow1.removeFromRight(70));

    panel.removeFromTop(6);
    bodyEditor.setBounds(panel.removeFromTop(100));
    panel.removeFromTop(4);
    editHintLabel.setBounds(panel.removeFromTop(18));
}
