#include "Editor.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new chaos::Processor();}
