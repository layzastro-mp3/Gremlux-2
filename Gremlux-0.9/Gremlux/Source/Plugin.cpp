#include "Editor.h"

juce::AudioProcessorEditor* GremlinProcessor::createEditor() { return new GremlinEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GremlinProcessor(); }
