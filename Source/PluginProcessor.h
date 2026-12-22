#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <vector>

struct Memo
{
    juce::int64 id = 0;
    int startBar = 1;
    int endBar = 1;
    juce::String title;
    juce::String body;
    juce::String tag;   // 要修正 / アイデア / 確認待ち / その他
    bool done = false;
};

class TrackMemoProcessor final : public juce::AudioProcessor
{
public:
    TrackMemoProcessor();
    ~TrackMemoProcessor() override = default;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Track Memo"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // UI thread only.
    std::vector<Memo> memos;
    juce::int64 nextId = 1;

    // Written from the audio thread, read from the UI thread.
    std::atomic<int> currentBar { 1 };
    std::atomic<bool> isPlaying { false };

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackMemoProcessor)
};
