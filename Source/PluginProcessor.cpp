#include "PluginProcessor.h"
#include "PluginEditor.h"

TrackMemoProcessor::TrackMemoProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool TrackMemoProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainIn == mainOut
        && (mainIn == juce::AudioChannelSet::mono()
            || mainIn == juce::AudioChannelSet::stereo());
}

void TrackMemoProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Passthrough: audio is left untouched. Only the playhead is observed.
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            isPlaying.store(position->getIsPlaying());

            if (auto ppq = position->getPpqPosition())
            {
                int beatsPerBar = 4;
                if (auto sig = position->getTimeSignature())
                    beatsPerBar = juce::jmax(1, sig->numerator);

                const int bar = (int) std::floor(*ppq / (double) beatsPerBar) + 1;
                currentBar.store(juce::jmax(1, bar));
            }
        }
    }

    // Clear any output channels that have no matching input.
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* TrackMemoProcessor::createEditor()
{
    return new TrackMemoEditor(*this);
}

void TrackMemoProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("TrackMemoState");
    state.setProperty("nextId", nextId, nullptr);

    for (const auto& memo : memos)
    {
        juce::ValueTree node("Memo");
        node.setProperty("id", memo.id, nullptr);
        node.setProperty("startBar", memo.startBar, nullptr);
        node.setProperty("endBar", memo.endBar, nullptr);
        node.setProperty("title", memo.title, nullptr);
        node.setProperty("body", memo.body, nullptr);
        node.setProperty("tag", memo.tag, nullptr);
        node.setProperty("done", memo.done, nullptr);
        state.addChild(node, -1, nullptr);
    }

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void TrackMemoProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    memos.clear();

    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml(*xml);
        if (! state.isValid())
            return;

        nextId = (juce::int64) state.getProperty("nextId", 1);

        for (auto node : state)
        {
            if (! node.hasType("Memo"))
                continue;

            Memo memo;
            memo.id = (juce::int64) node.getProperty("id", 0);
            memo.startBar = (int) node.getProperty("startBar", 1);
            memo.endBar = (int) node.getProperty("endBar", memo.startBar);
            memo.title = node.getProperty("title", "").toString();
            memo.body = node.getProperty("body", "").toString();
            memo.tag = node.getProperty("tag", "").toString();
            memo.done = (bool) node.getProperty("done", false);
            memos.push_back(memo);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TrackMemoProcessor();
}
