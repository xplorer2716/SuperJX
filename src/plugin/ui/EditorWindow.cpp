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

// RQ-DSN-008, RQ-GUI-022, DEC-DSN-007, DEC-GUI-002, DEC-GUI-009
EditorWindow::EditorWindow(juce::AudioProcessor& owner, SessionRelay& sessionRelay)
    : AudioProcessorEditor(owner), relay(sessionRelay), canvas(sessionRelay)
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
    canvas.connection().onAbout = [this] { showAbout(); };
    relay.setListener(this);
}

// DEC-GUI-002
EditorWindow::~EditorWindow()
{
    relay.setListener(nullptr);
}

// DEC-DSN-007
Canvas& EditorWindow::content() noexcept
{
    return canvas;
}

// RQ-GUI-022, DEC-GUI-008, DEC-GUI-009
void EditorWindow::showAbout()
{
    if (about == nullptr)
        about = std::make_unique<AboutWindow>(*this, [this] { callLater(*this, [this] { about.reset(); }); });
    about->toFront(true);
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

// DEC-GUI-002, DEC-GUI-004
void EditorWindow::soundChanged(const editor::SoundChange& change)
{
    canvas.soundChanged(change);
}

// RQ-GUI-012, DEC-GUI-002
void EditorWindow::connectionChanged()
{
    canvas.connectionChanged();
}

} // namespace superjx::plugin::ui
