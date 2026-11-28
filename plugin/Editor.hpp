#pragma once
#include "Processor.hpp"
#include <juce_gui_extra/juce_gui_extra.h>
namespace ec {
class Editor final:public juce::AudioProcessorEditor {
 class Surface;
 std::unique_ptr<Surface> surface;
public:
 explicit Editor(Processor&);
 ~Editor() override;
 void resized()override;
 bool captureQualityViews(const juce::File& directory);
};
}
