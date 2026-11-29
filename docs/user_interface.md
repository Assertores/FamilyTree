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
- **Language:** every text is shown in German ([REQ 0046](requirements/req_0046.md)). It is written in English in the code, as the source text of the Qt Linguist files, whose German translation is the first ([REQ 0004](requirements/req_0004.md)); the wireframes and Messages show the English source texts.
- **Keyboard:** every field that holds a value, e.g. a text, a list of tags or a table, has a label that names it as its buddy and marks one letter, so that Alt and that letter move the focus into the field; Tab moves through all fields, check boxes and buttons included, in the order they are shown. The letters are chosen in each translation, and no two labels of a window share one ([REQ 0057](requirements/req_0057.md)).
- **Unknown Details:** every window that shows or edits a Detail tells an unknown Detail apart from one known not to exist; an unknown Detail is never shown as if it did not exist ([REQ 0028](requirements/req_0028.md), [REQ 0052](requirements/req_0052.md)).
- **Colors:** colors come from the palette of the color scheme, or are mixed from its colors. A highlight does not hide what it highlights, and elements that lie next to each other have an outline that shows in every style ([REQ 0058](requirements/req_0058.md)).

## Data Entry Tool
<!-- One section per container of the architecture that has a graphical user interface, named like the container: what the user does with the application, and the rules that hold for all of its windows, followed by its Window Map, one subsection per window, and its Messages. -->
The data collector fills in one Person at a time in a single form, and saves it as a Person File; or opens a Person File to correct it. These rules hold for all of its windows:

- **Removing:** a × at the end of an entry removes it, e.g. a tag or a row. At the end of a row of a table, the × is no column of the table: it floats just outside the table, beside its row; the wireframes draw it as a column only because Salt cannot draw it otherwise.
- **Adding:** a "+" button attached below a list or a table, as wide as it, adds an entry. A "…" on a button means that it opens a dialog first, e.g. "+ …" opens a file dialog.
- **Order:** where the Person File keeps the order of entries, the data collector changes it by drag and drop. An entry takes the place of the one it is dropped on, as soon as the cursor is inside it; a line shows that place.
- **Commands:** commands that concern the whole Person File are entries of the menu "File" with the usual shortcuts, not buttons in the window. The menu "Help" holds what concerns the Data Entry Tool itself.

### Window Map
<!-- The windows and dialogs of the application as states, and the user actions and events that open and close them. -->
```mermaid
stateDiagram-v2
    state "Main Window" as main
    state "Unsaved Changes" as unsaved
    state "Opening a Person File (operating system)" as open
    state "Choosing a Person Folder (operating system)" as folder
    state "Choosing Media (operating system)" as media
    [*] --> main: start
    main --> open: Open
    open --> main: chosen or Cancel
    main --> folder: Save As, or first Save
    folder --> main: chosen or Cancel
    main --> media: … or + …
    media --> main: chosen or Cancel
    main --> unsaved: New, Open or closing with unsaved changes
    unsaved --> main: Cancel, or New
    unsaved --> open: Open
    unsaved --> [*]: closing
    main --> [*]: closing
```

Of the message boxes, only Unsaved Changes is in the map, as it decides where the data collector goes next; the [Messages](#messages) say when the others are shown, and lead back to the window they were shown over.

<!-- One subsection per window or dialog with a layout of its own, in the order the user meets them. A window of the operating system, e.g. a file dialog, gets no wireframe. -->
### Main Window
Scenarios: [Recording a Person](features/ftr_0007.md#recording-a-person), [Umlauts](features/ftr_0007.md#umlauts), [Remarks with several lines](features/ftr_0007.md#remarks-with-several-lines), [Recording that a Detail does not exist](features/ftr_0007.md#recording-that-a-detail-does-not-exist), [A field left empty](features/ftr_0007.md#a-field-left-empty), [Choosing where to save](features/ftr_0007.md#choosing-where-to-save), [German user interface](features/ftr_0007.md#german-user-interface), [Adding Media](features/ftr_0007.md#adding-media), [Media before the first save](features/ftr_0007.md#media-before-the-first-save), [A name without Enter](features/ftr_0007.md#a-name-without-enter), [A Place of Residence with only a name](features/ftr_0007.md#a-place-of-residence-with-only-a-name), [Taking back that a Detail does not exist](features/ftr_0007.md#taking-back-that-a-detail-does-not-exist), [Saving again](features/ftr_0007.md#saving-again), [Cancelling the folder dialog](features/ftr_0007.md#cancelling-the-folder-dialog), [Reaching a field from the keyboard](features/ftr_0007.md#reaching-a-field-from-the-keyboard), [Adding a date of death](features/ftr_0008.md#adding-a-date-of-death), [Keeping unknown keys](features/ftr_0008.md#keeping-unknown-keys), [A Detail known not to exist](features/ftr_0008.md#a-detail-known-not-to-exist), [Clearing a Detail](features/ftr_0008.md#clearing-a-detail), [A value of the wrong type](features/ftr_0008.md#a-value-of-the-wrong-type), [Opening a Person File with values that cannot be shown](features/ftr_0008.md#opening-a-person-file-with-values-that-cannot-be-shown), [Changing an entry](features/ftr_0010.md#changing-an-entry), [Giving up a change](features/ftr_0010.md#giving-up-a-change), [An empty change](features/ftr_0010.md#an-empty-change), [Removing an entry](features/ftr_0010.md#removing-an-entry), [Removing the last entry](features/ftr_0010.md#removing-the-last-entry), [Moving an entry](features/ftr_0010.md#moving-an-entry), [Moving an entry to the front](features/ftr_0010.md#moving-an-entry-to-the-front), [Seeing where an entry goes](features/ftr_0010.md#seeing-where-an-entry-goes), [Moving an entry with unknown keys](features/ftr_0010.md#moving-an-entry-with-unknown-keys), [Saving while an entry is being changed](features/ftr_0010.md#saving-while-an-entry-is-being-changed), [Leaving a changed entry](features/ftr_0010.md#leaving-a-changed-entry), [Typing after giving up a change](features/ftr_0010.md#typing-after-giving-up-a-change), [Changing an entry while a new one is typed](features/ftr_0010.md#changing-an-entry-while-a-new-one-is-typed), [Removing an entry while another one is changed](features/ftr_0010.md#removing-an-entry-while-another-one-is-changed), [Double clicking an entry that is being changed](features/ftr_0010.md#double-clicking-an-entry-that-is-being-changed), [Keeping the change of the other program](features/ftr_0011.md#keeping-the-change-of-the-other-program), [Replacing the change of the other program](features/ftr_0011.md#replacing-the-change-of-the-other-program), [Saving again after replacing](features/ftr_0011.md#saving-again-after-replacing), [Saving a Person File that was not changed](features/ftr_0011.md#saving-a-person-file-that-was-not-changed), [Written again with the same content](features/ftr_0011.md#written-again-with-the-same-content), [Deleted meanwhile](features/ftr_0011.md#deleted-meanwhile), [Closing with a Person File that was changed meanwhile](features/ftr_0011.md#closing-with-a-person-file-that-was-changed-meanwhile)

```plantuml
@startsalt
{+
  {* File | Help }
  {
    <b>Person | . | .
    Person ID: | "19     " | .
    . | . | .
    <b>Name | . | .
    <color:black>Title:</color> | "<color:gray><i>unknown</i></color>                " | [ ] does not exist
    First Names: | { [Anna ×] | [Maria ×] | "         " } | .
    <color:black>Title of Nobility:</color> | "<color:gray><i>does not exist</i></color>         " | [X] does not exist
    Last Names: | { [Huber ×] | "                 " } | .
    . | . | .
    <b>Birth and Death | . | .
    Gender: | ^female                    ^ | .
    Date of Birth: | "um 1850                   " | .
    Place of Birth: | "Würzburg                  " | .
    Date of Death: | "<color:gray><i>unknown</i></color>                " | [ ] does not exist
    Place of Death: | "<color:gray><i>unknown</i></color>                " | [ ] does not exist
    . | . | .
    <b>Life | . | .
    Professions: | { [Näherin ×] | [Wäscherin ×] | "       " } | .
    Places of Residence: | {
                  {#
                    Place                             | From         | To         | .
                    Würzburg    | 1850    | 1870 | [×]
                    Hamburg     | um 1871 | .    | [×]
                  }
                  [            +            ]
                } | .
    Remarks: | {+ Erzählte gern von ihrer Kindheit
                      am Main.
                      .
                      Quelle: Brief von 1902. } | .
    . | . | .
    <b>Media | . | .
    Recording: | { "erzaehlung.mp3      " | [×] | [ … ] } | .
    Pictures: | {
                {#
                  hochzeit.jpg                               | [×]
                  portrait_1890.png | [×]
                }
                [         + …        ]
              } | .
  }
}
@endsalt
```

- **States of a Detail:** every field is always visible, and shows the state of its Detail. An empty field shows "unknown" in grey. Next to an empty field, and only there, is a check box "does not exist"; checked, the field is greyed out and shows "does not exist". Once something is entered, the check box is hidden, and its space stays reserved so that nothing moves ([REQ 0052](requirements/req_0052.md)).
- **Person Id:** typed in by the data collector, who may follow a numbering of their own, e.g. one range of numbers per branch of the family; the tool suggests none ([REQ 0031](requirements/req_0031.md)).
- **Tags:** first names, last names and professions are tags. An entry is typed into the empty field after the tags, and becomes a tag with Enter, or when the field loses focus, e.g. on saving; a last name with spaces, e.g. "von der Au", stays one tag. A double click on a tag changes it in its place: Enter or leaving the field commits the new text, Escape keeps the old one, and so does an empty text, as only the × removes a tag. After Enter and Escape, the focus is in the empty field after the tags; a click or Tab leaves it where it went. While a tag is changed, it is as wide as it will be with the new text, so that nothing beside it moves when it is left.
- **Gender:** a combo box that suggests "female", "male" and "diverse" but takes any text ([REQ 0009](requirements/req_0009.md)). A suggestion that is picked is saved as the text shown, in the language shown, like any other text entered; gender is not interpreted ([vision](vision.md#non-goals)).
- **Places of Residence:** a table, because each one has three parts, any of which may stay empty. An empty cell is a part left out of the Person File. Without any Place of Residence, the header is hidden, so that "unknown" does not look like a row. The parts get no "does not exist", as only the Place of Residence as a whole is a Detail ([OQ 0030](open_questions.md)).
- **Remarks:** a multi-line editor that wraps long lines.
- **Media:** no "does not exist", since Media are not Details. The Recording is one field with a × that clears it and a "…" that chooses the file; the "+ …" below the Pictures adds one. The file dialog opens in the Person Folder, and the fields show the paths relative to it ([REQ 0011](requirements/req_0011.md)). Before the Person File is saved for the first time, there is no Person Folder yet, so both are disabled until then.
- **Saving:** "Save As …", and "Save" of a Person never saved, open the folder dialog of the operating system, in which the data collector chooses a Person Folder, or creates one with the dialog's own button for a new folder; the Person File is always named "data.json" in it ([REQ 0034](requirements/req_0034.md), [REQ 0001](requirements/req_0001.md)). After that, "Save" writes to the same place without asking.
- **Long window:** the content scrolls; the menu stays visible.
- **Menu "File":** "New" (Ctrl+N), "Open …" (Ctrl+O), "Save" (Ctrl+S) and "Save As …" (Ctrl+Shift+S), the standard shortcuts of the operating system. The window is closed with the close button of the operating system.
- **Menu "Help":** "About …" shows the message About.
- **Title of the window:** FILE as in the [Messages](#messages), or "New Person" for a Person never saved.

### Messages
<!-- The message boxes of the application: warnings, errors and questions to the user, with their text, in the original language if the texts are translated. What happens after the user answers is told by the scenario. -->
In the texts, FILE is the Person File with its Person Folder, e.g. "7_Karl_Huber/data.json", FOLDER the Person Folder, MEDIA the file name of a Picture or the Recording, ID the Person Id, and VERSION the version of Qt the Data Entry Tool runs with.

| Message | Shown when | Text | Buttons | Scenario |
| ---: | :--- | :--- | :--- | :--- |
| Unsaved Changes | New, Open … or closing the window, when the form was changed since the Person File was last opened or saved | The changes to "FILE" have not been saved yet. | Save, Discard, Cancel | [Leaving unsaved changes](features/ftr_0008.md#leaving-unsaved-changes), [New with unsaved changes](features/ftr_0008.md#new-with-unsaved-changes), [Open with unsaved changes](features/ftr_0008.md#open-with-unsaved-changes) |
| Unsaved New Person | the same, for a Person never saved | The new person has not been saved yet. | Save, Discard, Cancel | [Leaving unsaved changes](features/ftr_0008.md#leaving-unsaved-changes), [Cancelling the folder dialog while leaving](features/ftr_0008.md#cancelling-the-folder-dialog-while-leaving) |
| Other Format Version | Open … chooses a Person File of another Format Version | "FILE" was written by another version of the program and cannot be opened. | OK | [A Person File of an unsupported Format Version](features/ftr_0008.md#a-person-file-of-an-unsupported-format-version) |
| No Person File | Open … chooses a file that is no Person File | "FILE" is not a person file and cannot be opened. | OK | [Opening a file that is no Person File](features/ftr_0008.md#opening-a-file-that-is-no-person-file) |
| File Not Readable | Open … chooses a file that cannot be read, e.g. one the user may not read | "FILE" could not be read. Check that you may open it. | OK | [Opening a file that cannot be read](features/ftr_0008.md#opening-a-file-that-cannot-be-read) |
| Hidden Values | Open … opens a Person File with values the form cannot show, e.g. of the wrong type; FIELDS are the names of their fields | "FILE" holds values that cannot be shown: FIELDS. They are kept as long as nothing is entered in these fields; a new entry replaces them. | OK | [Opening a Person File with values that cannot be shown](features/ftr_0008.md#opening-a-person-file-with-values-that-cannot-be-shown) |
| Person Id Missing | Save or Save As … with an empty Person Id | Please enter a person ID. Without it, the person cannot be saved. | OK | [Saving without a Person Id](features/ftr_0007.md#saving-without-a-person-id) |
| Person File Exists | Save As, or the first Save, chooses a Person Folder that already holds a Person File other than the current one | "FILE" already exists. Saving replaces the person in it. | Replace, Cancel | [Saving into a Person Folder that is already used](features/ftr_0007.md#saving-into-a-person-folder-that-is-already-used) |
| Person Id Already Used | saving, when another Person File of the Data Folder has the same Person Id | The person ID ID is already used by "FILE". Every person needs a person ID of their own. | Save Anyway, Cancel | [Saving with a Person Id already in use](features/ftr_0007.md#saving-with-a-person-id-already-in-use) |
| Person File Changed | saving over the current Person File, when its content is no longer what the Data Entry Tool last read from it or wrote to it, or cannot be read any more | "FILE" was changed by another program since it was opened. Saving replaces that change. | Replace, Cancel | [Keeping the change of the other program](features/ftr_0011.md#keeping-the-change-of-the-other-program) |
| Media Outside the Person Folder | a Picture or the Recording is chosen from outside the Person Folder | "MEDIA" is not in the folder "FOLDER". Copy the file into this folder first, then choose it there. | OK | [Choosing Media outside the Person Folder](features/ftr_0007.md#choosing-media-outside-the-person-folder) |
| Saving Failed | writing the Person File fails | "FILE" could not be saved. Check that the folder is writable and the disk is not full. Your entries are still in the form. | OK | [Saving fails](features/ftr_0007.md#saving-fails) |
| About | Help, About … | This program uses Qt VERSION under the GNU Lesser General Public License, version 3, and on Windows the Microsoft Visual C++ Runtime under the Microsoft Software License Terms. The folder "licenses" next to the program holds more about both. | OK | [The Runtime Dependencies](features/ftr_0007.md#the-runtime-dependencies) |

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
