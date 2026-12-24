# ADR-STA-001: Standalone application shell

## Status
Accepted

## Context
JUCE makes the standalone program from the plugin (DEC-BLD-002) with an application and a window of its own. This window opens an
audio device at its start, calls the plugin with blocks of sound, and has one button, "Options", for the audio settings, the MIDI
inputs, and a state to save, load or reset. SuperJX makes no sound (RQ-STA-017), opens its MIDI ports itself (DEC-MID-002), and
needs a menu bar (RQ-STA-016) and settings kept between two runs (RQ-STA-003). The plugin in a host must not change
(RQ-STA-018), and the menus and the settings must be tested without a screen (RQ-BLD-003).

## Decision

### DEC-STA-001: Application class without audio
- **Statement**: The standalone target SHALL use its own `juce::JUCEApplication`, enabled by `JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP`, with a `juce::DocumentWindow` that holds the editor of one `Processor`, for opening no audio device.
- **Rationale**: JUCE plans this replacement, and the class replaced is the one that owns the audio device. The option is set on the standalone target only, so the VST3 bundle keeps the same code. `prepareToPlay()` and `processBlock()` are never called: neither the session nor the ports depend on them.

### DEC-STA-002: Menu model read when opened
- **Statement**: The menu bar SHALL use a `juce::MenuBarModel`, placed in the library that the tests share, that reads the relay and the window each time a menu opens, for holding no copy of a setting.
- **Rationale**: Same rule as DEC-GUI-004. The ticks are then right whatever changed the setting, and the relay keeps one listener, the editor window. The entries for the ports, the channel and the transport come from the functions of the menu of the connection state (RQ-GUI-014), so that both offer the same choices.

### DEC-STA-003: Menu bar inside the window
- **Statement**: The window SHALL show the bar with `juce::MenuBarComponent`, above the editor and outside its scaled canvas, on Windows, and use the menu bar of the system on macOS, for following the habits of each one.
- **Rationale**: The canvas keeps its size and its proportions (RQ-DSN-008), and the bar stays readable at 75 %. The look comes from `ControlLookAndFeel` and the tokens.

### DEC-STA-004: JSON file for the settings of the application
- **Statement**: The application SHALL use one JSON text, with a format number, in the file `SuperJX/settings.json` of the application data folder of the user, replaced as a whole at each choice, for keeping its MIDI settings.
- **Rationale**: Same form as the state of the plugin (DEC-DAW-006): the functions that turn the MIDI settings into JSON and back are shared, so that RQ-DAW-007 uses them for the project. Writing a temporary file, then renaming it, leaves either the earlier file or the new one after an abrupt end. With several instances, the last choice wins. The file that the window of JUCE left in the same folder is ignored.

### DEC-STA-005: Application code in the standalone target only
- **Statement**: The build SHALL compile the application class, its window and the storage of its file in the standalone target only, for keeping them out of the plugin.
- **Rationale**: The compiler then proves RQ-STA-018: the VST3 bundle has no code to read the file. What is shared, such as the menu model, the JSON text and the restoration of a port by its name, works on the relay it is given, without any static variable, since several plugins live in one process.

### DEC-STA-006: Canvas width beside the MIDI settings
- **Statement**: The application SHALL write the width of its canvas as an optional value of the same JSON text, half a second after the last change of size and when it quits, for restoring its window (RQ-STA-019).
- **Rationale**: The width gives the scale, since the proportions are fixed. Dragging the corner gives tens of sizes per second, which are not worth a file each. The value is added by the storage of the application: the MIDI settings shared with the plugin do not know it (DEC-STA-005). It is optional, so that the number of the format does not change and the files already written stay valid.

## Consequences
- **Easier**: adding the settings window of RQ-STA-013 in a class of the project; saving the MIDI settings in a project (RQ-DAW-007).
- **Harder**: the project now has to follow the changes of JUCE in this format; the limits of the size of the window must count the bar.
- **Constrained**: saving, loading and resetting the state, which the button of JUCE offered, are gone. They did nothing, since the plugin saves no state yet (RQ-DAW-006).

## Alternatives Considered
- **Window of JUCE with its button hidden**: the audio device would still be opened, and would fail on a computer without one.
- **Class derived from `StandaloneFilterWindow`**: its holder creates the audio device in its constructor.
- **Program apart from the plugin target**: a second list of sources and options, against DEC-BLD-002.
- **Menu bar in the plugin as well**: a host has its own menus, and the connection state already opens the settings (RQ-GUI-014).

- **`juce::ApplicationProperties`**: simple, but its XML file of single values would need a second format for the project, and it hides whether the file was damaged.
- **Settings saved at the end only**: fewer writings, but an abrupt end loses the choices.

## Diagram

```mermaid
classDiagram
    class StandaloneApp {
        initialise()
        systemRequestedQuit()
    }
    class StandaloneWindow {
        menu bar
        editor
    }
    class MainMenu {
        <<MenuBarModel>>
        getMenuBarNames()
        getMenuForIndex()
    }
    class SettingsFile {
        load()
        save(settings)
    }
    class MidiSettings {
        ports, channel
        transport, delay
        toJson()
        fromJson()
    }
    class Processor
    class EditorWindow
    class SessionRelay
    StandaloneApp *-- Processor
    StandaloneApp *-- StandaloneWindow
    StandaloneWindow *-- MainMenu
    StandaloneWindow *-- EditorWindow : createEditor()
    Processor *-- SessionRelay
    StandaloneApp *-- SettingsFile
    SettingsFile ..> MidiSettings : JSON text
    MidiSettings ..> SessionRelay : taken from, applied to
    MainMenu --> SessionRelay : reads and chooses
    MainMenu --> EditorWindow : reads and sets the size
    EditorWindow --> SessionRelay : listens
```

```mermaid
sequenceDiagram
    actor U as User
    participant B as Menu bar
    participant M as MainMenu
    participant R as SessionRelay
    participant W as EditorWindow
    U->>B: opens MIDI
    B->>M: getMenuForIndex(MIDI)
    M->>R: availablePorts(), portState(), channel, transport, delay
    M-->>B: entries, with the choices in use ticked
    U->>B: chooses an output
    B->>R: choosePort(output, identifier)
    R->>W: connectionChanged()
    W->>W: shows the port in the connection state
```

```mermaid
sequenceDiagram
    participant A as StandaloneApp
    participant F as SettingsFile
    participant R as SessionRelay
    participant P as MIDI ports
    A->>F: load()
    alt readable
        F-->>A: settings
        A->>R: apply(settings)
        R->>P: open by identifier, then by name
        P-->>R: open, or failed with the saved name
    else missing or damaged
        F-->>A: nothing, or the reason to report
    end
    Note over A,R: nothing is sent to the synthesizer
    R->>A: a setting was chosen
    A->>F: save(settings), in place of the earlier file
```
