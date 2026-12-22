# From the built-in JUCE GUI to a skinned GUI

This document explains how `RandomMidi` moves from the default Projucer-style
editor in `Source/step01` to the rack-panel skinned editor in `Source/step02`.

The audio processor is unchanged between the two steps. Only the editor is
redesigned: the skin image provides the visual background, and two JUCE
components are placed on top of it:

- a push-button over the round hardware button in the picture;
- a dynamic LED display over the three-digit window in the picture.

The plugin keeps the same behaviour as step 1: the push-button toggles
`RandomMidiAudioProcessor::manualPlay`, and the display shows the MIDI note
currently produced by the processor.

## 1. Project layout

Each tutorial step is a self-contained copy of the plugin sources:

```text
Source/
  step01/          # original built-in editor
  step02/          # skinned editor
Assets/
  module_2u.jpeg   # rack-panel skin (512 x 2048 px)
docs/
  skinning-guide.md
```

CMake builds one step at a time. `step02` is the default; select `step01` with:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRANDOMMIDI_STEP=step01
cmake --build build
```

Or build the current step with:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRANDOMMIDI_STEP=step02
cmake --build build
```

## 2. Step 1: keep the original editor as a reference

Before changing anything, the original four files are moved to
`Source/step01`:

```text
Source/step01/PluginProcessor.h
Source/step01/PluginProcessor.cpp
Source/step01/PluginEditor.h
Source/step01/PluginEditor.cpp
```

`Source/step02` starts as a copy of `step01`. Only
`Source/step02/PluginEditor.h` and `Source/step02/PluginEditor.cpp` are
modified.

## 3. Embed the skin image in the binary

A plugin should not depend on an image being present next to the `.vst3` or
`.so` file. The image is therefore embedded at compile time.

1. Copy the picture to `Assets/module_2u.jpeg` (512 x 2048 px).
2. Declare a binary-data target in `CMakeLists.txt`:

```cmake
juce_add_binary_data(RandomMidiAssets
    SOURCES
        Assets/module_2u.jpeg
    NAMESPACE RandomMidiAssets
    HEADER_NAME RandomMidiAssets.h
)
```

3. Link the target to the plugin:

```cmake
target_link_libraries(RandomMidi
    PRIVATE
        RandomMidiAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
```

JUCE generates `RandomMidiAssets.h` in the build directory. In the editor
source, load the image from memory:

```cpp
#include "RandomMidiAssets.h"

skinImage = juce::ImageCache::getFromMemory (
    RandomMidiAssets::module_2u_jpeg,
    RandomMidiAssets::module_2u_jpegSize);
jassert (skinImage.isValid());
```

The symbol name comes from the filename: `module_2u.jpeg` becomes
`module_2u_jpeg`.

## 4. Measure the interactive areas of the skin

The editor is laid out in the coordinate system of the source image
(512 x 2048). On `Assets/module_2u.jpeg`:

| Element | X | Y | Width | Height |
| --- | ---: | ---: | ---: | ---: |
| LED inner window | 112 | 952 | 288 | 140 |
| Round push-button | 177 | 1572 | 156 | 156 |

These values are kept as constants in `PluginEditor.cpp`:

```cpp
constexpr float skinWidth  = 512.0f;
constexpr float skinHeight = 2048.0f;

const juce::Rectangle<float> buttonSourceArea  { 177.0f, 1572.0f, 156.0f, 156.0f };
const juce::Rectangle<float> displaySourceArea { 112.0f, 952.0f, 288.0f, 140.0f };
```

The editor keeps the same 1:4 aspect ratio as the artwork. A comfortable
on-screen size is 180 x 720 px.

## 5. Replace the built-in controls in the editor header

In `step01`, the editor owns a `juce::TextButton` and a `juce::Label`. In
`step02` these are replaced by two dedicated components and the skin image:

```cpp
class RandomMidiAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit RandomMidiAudioProcessorEditor (RandomMidiAudioProcessor&);
    ~RandomMidiAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class RackButton;
    class LedDisplay;

    void timerCallback() override;

    RandomMidiAudioProcessor& audioProcessor;
    juce::Image skinImage;

    std::unique_ptr<RackButton> playStopButton;
    std::unique_ptr<LedDisplay> noteDisplay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RandomMidiAudioProcessorEditor)
};
```

Using `std::unique_ptr` with forward declarations keeps the header small; the
nested classes are defined in `PluginEditor.cpp`.

## 6. Draw the skin as the background

`paint()` fills the editor with black and draws the image stretched to the
component bounds:

```cpp
void RandomMidiAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    if (skinImage.isValid())
        g.drawImage (skinImage, getLocalBounds().toFloat(),
                     juce::RectanglePlacement::stretchToFit);
}
```

Because the editor has the same aspect ratio as the image, stretching does not
distort it. For a resizable editor, keep the aspect ratio fixed with a
`ComponentBoundsConstrainer` or compute a letterboxed destination rectangle.

## 7. Add the push-button

The push-button is an overlay placed exactly over the hardware button in the
picture. It derives from `juce::Button`, so it gets mouse handling, keyboard
focus, toggling and accessibility for free:

```cpp
class RandomMidiAudioProcessorEditor::RackButton : public juce::Button
{
public:
    RackButton() : juce::Button ("Start / Stop")
    {
        setClickingTogglesState (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override
    {
        auto area = getLocalBounds().toFloat().reduced (1.0f);

        if (getToggleState())
        {
            g.setColour (juce::Colour (0xffff5a36).withAlpha (0.18f));
            g.fillEllipse (area);
            g.setColour (juce::Colour (0xffff5a36).withAlpha (0.75f));
            g.drawEllipse (area.reduced (1.5f), 1.5f);
        }

        if (shouldDrawButtonAsDown)
        {
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.fillEllipse (area);
        }
        else if (shouldDrawButtonAsHighlighted)
        {
            g.setColour (juce::Colours::white.withAlpha (0.14f));
            g.fillEllipse (area);
        }
    }
};
```

The component is mostly transparent: the metal button comes from the skin
image, while `paintButton()` only adds hover, pressed and active-state feedback.

In the editor constructor, the button is wired to the existing processor state:

```cpp
playStopButton = std::make_unique<RackButton>();
playStopButton->setToggleState (audioProcessor.manualPlay.load(),
                                juce::dontSendNotification);
playStopButton->onClick = [this]
{
    audioProcessor.manualPlay.store (playStopButton->getToggleState());
};
addAndMakeVisible (*playStopButton);
```

This is the same logic as the original `TextButton`, including the toggle
behaviour that lets the user generate notes even when the DAW transport is
stopped.

## 8. Add the LED display

The skin image contains a static `0.0.0.` display. The `LedDisplay` component
covers that window with a dark rounded rectangle and draws three seven-segment
digits itself:

```cpp
class RandomMidiAudioProcessorEditor::LedDisplay : public juce::Component
{
public:
    LedDisplay() { setInterceptsMouseClicks (false, false); }

    void setText (const juce::String& newText)
    {
        if (text != newText)
        {
            text = newText;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto window = getLocalBounds().toFloat();

        // Hide the static 0.0.0. baked into the skin.
        g.setColour (juce::Colour (0xff180b0a));
        g.fillRoundedRectangle (window, window.getHeight() * 0.08f);

        // Split the window into three digit cells and call drawDigit().
        // ...
    }

private:
    static void drawDigit (juce::Graphics&, juce::Rectangle<float>, juce::juce_wchar);

    juce::String text { "---" };
};
```

`drawDigit()` maps characters to the seven segments `a`..`g`. Lit segments are
drawn in red with a soft glow pass; unlit segments are drawn in very dark red
for a realistic LED look. The display supports the digits `0`-`9` and `-`.

Like the original `Label`, the display is refreshed from the editor timer at
30 Hz without touching the audio thread directly:

```cpp
void RandomMidiAudioProcessorEditor::timerCallback()
{
    const int note = audioProcessor.currentMidiNote.load();

    if (note >= 0)
        noteDisplay->setText (juce::String (note).paddedLeft ('0', 3));
    else
        noteDisplay->setText ("---");
}
```

The display shows the MIDI note number as three digits (`048`-`072` in the
current C minor range), or `---` when no note is playing.

## 9. Map skin coordinates to component bounds

Both overlays are positioned in `resized()` using the same scale as the skin
image:

```cpp
void RandomMidiAudioProcessorEditor::resized()
{
    const auto mapToComponent = [this] (juce::Rectangle<float> sourceArea)
    {
        const float scaleX = static_cast<float> (getWidth()) / skinWidth;
        const float scaleY = static_cast<float> (getHeight()) / skinHeight;

        return juce::Rectangle<int> (
            juce::roundToInt (sourceArea.getX() * scaleX),
            juce::roundToInt (sourceArea.getY() * scaleY),
            juce::roundToInt (sourceArea.getWidth() * scaleX),
            juce::roundToInt (sourceArea.getHeight() * scaleY));
    };

    playStopButton->setBounds (mapToComponent (buttonSourceArea));
    noteDisplay->setBounds (mapToComponent (displaySourceArea));
}
```

The constructor finishes with:

```cpp
setSize (180, 720);
startTimerHz (30);
```

## 10. Checklist when skinning another plugin

1. Keep a copy of the previous editor so the UI change can be compared.
2. Embed the skin with `juce_add_binary_data` rather than loading a path at
   runtime.
3. Measure the clickable/display regions in source-image pixels.
4. Keep the editor aspect ratio or map bounds through one scaling helper.
5. Use `juce::Button` subclasses (or `DrawableButton`) for hardware controls so
   mouse, keyboard and accessibility behaviour stay standard.
6. Cover any baked-in artwork widgets with a component or draw over them.
7. Keep the audio thread and UI separated: publish values through atomics or
   `AudioProcessorValueTreeState`, then read them from a `juce::Timer`.
8. Check the result at the final window size and with HiDPI scaling enabled.
9. Remove unused built-in widgets from the header so no stale state remains.

## Files changed between step01 and step02

| File | Change |
| --- | --- |
| `CMakeLists.txt` | Selects the step via `RANDOMMIDI_STEP`; adds `RandomMidiAssets` |
| `Assets/module_2u.jpeg` | New skin image |
| `Source/step02/PluginEditor.h` | Replaces `TextButton`/`Label` with `RackButton`/`LedDisplay` |
| `Source/step02/PluginEditor.cpp` | Skinned painting, overlays, seven-segment display |
| `Source/step02/PluginProcessor.*` | Unchanged from step01 |
