// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/EditorWindow.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

namespace superjx::plugin::ui
{

namespace
{

/// Length of the window for a length of the canvas (RQ-DSN-008).
int scaled(float length, float scale)
{
    return juce::roundToInt(length * scale);
}

} // namespace

// RQ-DSN-008, DEC-DSN-007
EditorWindow::EditorWindow(juce::AudioProcessor& owner) : AudioProcessorEditor(owner)
{
    setOpaque(true);
    addAndMakeVisible(canvas);
    setSize(canvas.getWidth(), canvas.getHeight());
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(design::canvasWidth) / design::canvasHeight);
    setResizeLimits(scaled(design::canvasWidth, design::canvasScaleMinimum),
                    scaled(design::canvasHeight, design::canvasScaleMinimum),
                    scaled(design::canvasWidth, design::canvasScaleMaximum),
                    scaled(design::canvasHeight, design::canvasScaleMaximum));
}

// RQ-DSN-013: what a host that ignores the proportions leaves around the canvas.
void EditorWindow::paint(juce::Graphics& g)
{
    g.fillAll(toJuce(design::surfacePanelDark));
}

// RQ-DSN-008, DEC-DSN-007: the only place that knows the scale.
void EditorWindow::resized()
{
    const float scale = juce::jmin(static_cast<float>(getWidth()) / design::canvasWidth,
                                   static_cast<float>(getHeight()) / design::canvasHeight);
    canvas.setTransform(juce::AffineTransform::scale(scale));
}

} // namespace superjx::plugin::ui
