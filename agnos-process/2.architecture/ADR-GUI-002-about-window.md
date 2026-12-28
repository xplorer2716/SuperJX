# ADR-GUI-002: About window

## Status
Accepted

## Context
The same About window is needed in the standalone program and in the plugin (RQ-GUI-022), with a list of the components
(RQ-GUI-023) read from the inventory of DEC-BLD-010. Xplorer has both, as dialogs of an application (`juce/app/src/Dialogs.cpp`,
`SbomReader.cpp`, commit 3345327). In a host, a modal dialog is forbidden (DEC-GUI-005), and the host can destroy the window of
SuperJX at any time.

## Decision

### DEC-GUI-008: Non-modal window owned by the editor
- **Statement**: The editor window SHALL use its own non-modal `juce::DocumentWindow`, kept above the host, for the About window, and close it at its own destruction.
- **Rationale**: The same code serves the plugin and the application, the host is never blocked, and no window outlives the code of the plugin. The settings window works in the same way, but in the application only (DEC-STA-014).

### DEC-GUI-009: One request for both menus
- **Statement**: The menu Help and the menu of the connection state SHALL use one function of the editor window for opening the About window.
- **Rationale**: Only one window can then exist, whichever menu is used (RQ-GUI-022).

### DEC-GUI-010: Inventory reader apart from the window
- **Statement**: The plugin SHALL use one function that turns the SPDX text into a sorted list or a reason of failure for the list of the components.
- **Rationale**: Tested without a window, as `SbomReader` of Xplorer (FACT-XPR-476), and adapted from it.

### DEC-GUI-011: Look of the design system
- **Statement**: The About window SHALL use the dark tokens of the settings window for its colours and its sizes.
- **Rationale**: The About window of Xplorer is white, with a photograph: in SuperJX, all the windows share one look (ADR-DSN-001). The wordmark of the editor window takes the place of the photograph and of the title (owner, 2026-12-28): `drawWordmark()` gets the place where it draws, so that both windows share one drawing.

## Consequences
- **Easier**: reading the version and the licences from a host.
- **Harder**: a second kind of window to try in the hosts, with TASK-DAW-003.
- **Constrained**: the text of the inventory is in English, as the program (RQ-GUI-015).

## Alternatives Considered
- **Panel drawn inside the canvas**: never hidden by the host, but scaled with the window, and unlike the settings window.
- **Dialog of the system**: no clickable address nor list.
- **Application only**: refused by the owner.

## Diagram

```mermaid
classDiagram
    class EditorWindow {
        showAbout()
    }
    class MainMenu
    class ConnectionMenu["connectionMenu()"]
    class AboutWindow {
        version
        addresses
    }
    class ComponentsWindow {
        rows or reason
    }
    class InventoryReader {
        readInventory(text)
    }
    MainMenu --> EditorWindow : Help
    ConnectionMenu --> EditorWindow : last entry
    EditorWindow *-- "0..1" AboutWindow
    AboutWindow *-- "0..1" ComponentsWindow
    ComponentsWindow --> InventoryReader
```

```mermaid
sequenceDiagram
    participant U as User
    participant M as Menu
    participant E as EditorWindow
    participant A as AboutWindow
    participant C as ComponentsWindow
    U->>M: About SuperJX...
    M->>E: showAbout()
    E->>A: create, or bring to the front
    U->>A: Dependencies...
    A->>C: create with the inventory
    U->>A: Escape
    A->>E: close, once the event has ended
    E->>A: destroy, with its list
```
