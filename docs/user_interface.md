---
Author: Andreas Edmeier
Created at: 2026-11-28
Last reviewed: 2026-11-28
---
# Family Tree User Interface

## Principles
<!-- Rules that hold for every window of every application, each with the requirement it follows. A rule that holds for one application only goes into the introduction of its section, a rule for one window only into the section of that window. -->
<!-- TEMPLATE
- **TOPIC:** RULE ([REQ 0000](requirements/req_0000.md))
-->

## <!-- APPLICATION --> TEMPLATE
<!-- One section per container of the architecture that has a graphical user interface, named like the container: what the user does with the application, and the rules that hold for all of its windows, followed by its Window Map, one subsection per window, and its Messages. -->

### Window Map
<!-- The windows and dialogs of the application as states, and the user actions and events that open and close them. -->
<div hidden>
```mermaid
stateDiagram-v2
    state "WINDOW" as window
    state "DIALOG" as dialog
    [*] --> window: APPLICATION STARTS
    window --> dialog: USER ACTION OR EVENT
    dialog --> window: USER ACTION
    window --> [*]: USER ACTION
```
</div>

<!-- One subsection per window or dialog with a layout of its own, in the order the user meets them. A window of the operating system, e.g. a file dialog, gets no wireframe. -->
<!-- TEMPLATE
### WINDOW
Scenarios: [SCENARIO NAME](features/ftr_0000.md#scenario-name), [SCENARIO NAME](features/ftr_0000.md#scenario-name)

```plantuml
@startsalt
{+
  {* MENU | MENU }
  {
    LABEL: | "FIELD          "
    LABEL: | ^CHOICE       ^
    . | .
    [BUTTON] | [BUTTON]
  }
}
@endsalt
```

- **PART:** how it is operated, and what the wireframe cannot show ([REQ 0000](requirements/req_0000.md))
-->

<!-- ### Messages
only if the application shows message boxes -->
<!-- The message boxes of the application: warnings, errors and questions to the user, with their text, in the original language if the texts are translated. What happens after the user answers is told by the scenario. -->
<!-- TEMPLATE
| Message | Shown when | Text | Buttons | Scenario |
| ---: | :--- | :--- | :--- | :--- |
| NAME | the user action or event that shows it | TEXT | BUTTON, BUTTON | [SCENARIO NAME](features/ftr_0000.md#scenario-name) |
-->

## See Also
 - [Architecture](architecture.md) the containers and components that build the windows
 - [DEP 0009](dependencies/dep_0009.md) the tool that renders the wireframes
