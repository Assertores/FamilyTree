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
- **Keyboard:** every field that holds a value, e.g. a text, a list of tags or a table, has a label that names it as its buddy and marks one letter, so that Alt and that letter move the focus into the field; Tab moves through all fields, check boxes and buttons included, in the order they are shown, and what gets the focus is scrolled into view. The letters are chosen in each translation, and no two labels of a window share one ([REQ 0057](requirements/req_0057.md)).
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
- **Places of Residence:** a table, because each one has three parts, any of which may stay empty. An empty cell is a part left out of the Person File. Without any Place of Residence, the header is hidden, so that "unknown" does not look like a row. The parts get no "does not exist", as only the Place of Residence as a whole is a Detail; a part known not to exist is written as text, e.g. "bis zum Tod" as the end ([OQ 0030](open_questions.md)).
- **Remarks:** a multi-line editor that wraps long lines.
- **Media:** no "does not exist", since Media are not Details. The Recording is one field with a × that clears it and a "…" that chooses the file; the "+ …" below the Pictures adds one. The file dialog opens in the Person Folder, and the fields show the paths relative to it ([REQ 0011](requirements/req_0011.md)). Before the Person File is saved for the first time, there is no Person Folder yet, so both are disabled until then.
- **Saving:** "Save As …", and "Save" of a Person never saved, open the folder dialog of the operating system, in which the data collector chooses a Person Folder, or creates one with the dialog's own button for a new folder; the Person File is always named "data.json" in it ([REQ 0034](requirements/req_0034.md), [REQ 0001](requirements/req_0001.md)). After that, "Save" writes to the same place without asking.
- **Long window:** the content scrolls; the menu stays visible. Whenever another Person is shown, by "New" or "Open …", it starts at the top, with the focus in the field of the Person Id.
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
| About | Help, About … | This program uses:<br>- Qt VERSION, under the GNU Lesser General Public License, version 3<br>- on Windows, the Microsoft Visual C++ Runtime, under the Microsoft Software License Terms<br><br>See the "licenses" folder for more details. | OK | [The Runtime Dependencies](features/ftr_0007.md#the-runtime-dependencies) |

## Browsing Application
<!-- One section per container of the architecture that has a graphical user interface, named like the container: what the user does with the application, and the rules that hold for all of its windows, followed by its Window Map, one subsection per window, and its Messages. -->
The family member opens a Data Folder and walks through the family from Person to Person, starting with a search. These rules hold for all of its windows:

- **Selected Person:** at any time at most one Person is selected, and every part of the window that shows a Person shows that one. Selecting another one changes all of them together.
- **Cards:** a card is a box that stands for a Person and shows a few of their Details. It shows the title, the first of the first names, the title of nobility and the first of the last names in its first line; the date and the place of birth after "*" in the second; and the date and the place of death after "†" in the third. The first line of a Person who has a Recording ends in "♪". A Detail without a text is left out, with the comma or the sign beside it, and so is a line without any text, as only the Details tell unknown apart from known not to exist. If the first line has no text at all, it shows "name unknown" in grey and the Person Id. It looks the same wherever it is shown. Highlighted, it has a faint background and a thicker outline in the color of the highlight, and no bold text, as that would change its size. Where the focus is shows a thin dotted line within it, only while the keyboard is used, so that the focus that a click left behind is not taken for the selection. A click on it, or Enter while it has the focus, selects its Person.
- **Title:** the title of the window is "Family Tree".
- **Commands:** the menu "File" holds "Open Data Folder …" (Ctrl+O), the menu "Help" holds "About …", which shows the message About. The windows are closed with the close button of the operating system.

### Window Map
<!-- The windows and dialogs of the application as states, and the user actions and events that open and close them. -->
```mermaid
stateDiagram-v2
    direction LR
    state "Start, or Main Window once a Data Folder is open" as window
    state "Choosing the Data Folder (operating system)" as folder
    state "Data Folder not opened (message)" as failed
    state "Warnings" as warnings
    [*] --> window: start
    window --> folder: Open
    folder --> window: opened or Cancel
    folder --> failed: not opened
    failed --> folder: Choose Another Folder
    failed --> window: OK
    failed --> warnings: Show
    window --> warnings: Show, in the notice
    warnings --> window: Close
    window --> [*]: closing
```

Start and Main Window are one state, as every dialog leads back to the one of them it was opened from; opening a Data Folder leads from Start to the Main Window. The message Data Folder not opened stands for the first four [Messages](#messages-1), which decide where the family member goes next. About leads back to the window it was shown over.

<!-- One subsection per window or dialog with a layout of its own, in the order the user meets them. A window of the operating system, e.g. a file dialog, gets no wireframe. -->
### Start
Scenarios: [Opening a Data Folder](features/ftr_0001.md#opening-a-data-folder), [Conflicting Generations](features/ftr_0001.md#conflicting-generations), [A folder that cannot be read](features/ftr_0001.md#a-folder-that-cannot-be-read), [A folder without Persons](features/ftr_0001.md#a-folder-without-persons)

```plantuml
@startsalt
{+
  {* File | Help }
  {
    . | . | .
    . | [ Open Data Folder … ] | .
    . | . | .
  }
}
@endsalt
```

- **Open Data Folder:** opens the folder dialog of the operating system at the folder that was opened last, also after a restart ([REQ 0026](requirements/req_0026.md)). The Browsing Application always starts here, and never opens a Data Folder by itself.

### Main Window
Scenarios: [Opening a Data Folder](features/ftr_0001.md#opening-a-data-folder), [A Person File with an unsupported Format Version](features/ftr_0001.md#a-person-file-with-an-unsupported-format-version), [Keeping the open Data Folder](features/ftr_0001.md#keeping-the-open-data-folder), [Without a Relations File](features/ftr_0001.md#without-a-relations-file), [A malformed Person File](features/ftr_0001.md#a-malformed-person-file), [The same Person Id twice](features/ftr_0001.md#the-same-person-id-twice), [Searching for a second first name](features/ftr_0002.md#searching-for-a-second-first-name), [Searching for part of a name](features/ftr_0002.md#searching-for-part-of-a-name), [Empty search fields are ignored](features/ftr_0002.md#empty-search-fields-are-ignored), [A missing Detail does not match](features/ftr_0002.md#a-missing-detail-does-not-match), [Nothing searched yet](features/ftr_0002.md#nothing-searched-yet), [Searching without any entry](features/ftr_0002.md#searching-without-any-entry), [Everything must match](features/ftr_0002.md#everything-must-match), [Only some must match](features/ftr_0002.md#only-some-must-match), [Several first names](features/ftr_0002.md#several-first-names), [A name without Enter](features/ftr_0002.md#a-name-without-enter), [Searching for a place of residence](features/ftr_0002.md#searching-for-a-place-of-residence), [Nobody found](features/ftr_0002.md#nobody-found), [The order of the Persons found](features/ftr_0002.md#the-order-of-the-persons-found), [Changing a field after a search](features/ftr_0002.md#changing-a-field-after-a-search), [Selecting a Person found](features/ftr_0002.md#selecting-a-person-found), [Searching in another Data Folder](features/ftr_0002.md#searching-in-another-data-folder), [Seeing every Detail](features/ftr_0003.md#seeing-every-detail), [Dates are shown as written](features/ftr_0003.md#dates-are-shown-as-written), [Unknown Details](features/ftr_0003.md#unknown-details), [A Detail known not to exist](features/ftr_0003.md#a-detail-known-not-to-exist), [A Detail in another script](features/ftr_0003.md#a-detail-in-another-script), [Nobody selected](features/ftr_0003.md#nobody-selected), [A card with missing parts](features/ftr_0003.md#a-card-with-missing-parts), [A card without a name](features/ftr_0003.md#a-card-without-a-name), [Parents above and Children below](features/ftr_0012.md#parents-above-and-children-below), [Whichever way a Relation is written](features/ftr_0012.md#whichever-way-a-relation-is-written), [A marriage](features/ftr_0012.md#a-marriage), [A Relation from the other Person](features/ftr_0012.md#a-relation-from-the-other-person), [Walking from Person to Person](features/ftr_0012.md#walking-from-person-to-person), [Going back](features/ftr_0012.md#going-back), [Several Relations to the same Person](features/ftr_0012.md#several-relations-to-the-same-person), [Relations of different kinds to the same Person](features/ftr_0012.md#relations-of-different-kinds-to-the-same-person), [A Person without Relations](features/ftr_0012.md#a-person-without-relations), [The closest family](features/ftr_0004.md#the-closest-family), [One step further](features/ftr_0004.md#one-step-further), [Families stay whole](features/ftr_0004.md#families-stay-whole), [A Person without a family](features/ftr_0004.md#a-person-without-a-family), [Changing the Distance](features/ftr_0004.md#changing-the-distance), [The Distance stays with the next Person](features/ftr_0004.md#the-distance-stays-with-the-next-person), [Selecting a Person in the Family Tree](features/ftr_0004.md#selecting-a-person-in-the-family-tree), [The Distance starts at 1](features/ftr_0004.md#the-distance-starts-at-1), [A Distance beyond the family](features/ftr_0004.md#a-distance-beyond-the-family), [A Child further down](features/ftr_0004.md#a-child-further-down), [Moving the Family Tree](features/ftr_0004.md#moving-the-family-tree), [Zooming](features/ftr_0004.md#zooming), [Listening to a story](features/ftr_0005.md#listening-to-a-story), [Pausing and continuing](features/ftr_0005.md#pausing-and-continuing), [A Person without a story](features/ftr_0005.md#a-person-without-a-story), [Seeing who has a story](features/ftr_0005.md#seeing-who-has-a-story), [Walking on while listening](features/ftr_0005.md#walking-on-while-listening), [Back to the storyteller](features/ftr_0005.md#back-to-the-storyteller), [Another story](features/ftr_0005.md#another-story), [Jumping forward and back](features/ftr_0005.md#jumping-forward-and-back), [Faster and slower](features/ftr_0005.md#faster-and-slower), [With the media keys](features/ftr_0005.md#with-the-media-keys), [At the end](features/ftr_0005.md#at-the-end), [A Recording whose file is missing](features/ftr_0005.md#a-recording-whose-file-is-missing), [A Recording that cannot be played](features/ftr_0005.md#a-recording-that-cannot-be-played), [Another Data Folder](features/ftr_0005.md#another-data-folder), [Before any story](features/ftr_0005.md#before-any-story), [Looking at the Pictures](features/ftr_0006.md#looking-at-the-pictures), [Switching between the Pictures](features/ftr_0006.md#switching-between-the-pictures), [After moving the Data Folder](features/ftr_0006.md#after-moving-the-data-folder), [A Person without Pictures](features/ftr_0006.md#a-person-without-pictures), [Round and round](features/ftr_0006.md#round-and-round), [Another Person](features/ftr_0006.md#another-person), [A single Picture](features/ftr_0006.md#a-single-picture), [A Picture whose file is missing](features/ftr_0006.md#a-picture-whose-file-is-missing), [A Picture that cannot be shown](features/ftr_0006.md#a-picture-that-cannot-be-shown), [Opening with the operating system](features/ftr_0006.md#opening-with-the-operating-system)

#### Tab Search
```plantuml
@startsalt
{+
  {* File | Help }
  { Not everything in the Data Folder could be read. | [Show …] | [×] }
  { [<] | [>] | <b>Anna Huber </b> }
  {
    {
      {/ <b>Search </b> | Relations | Family Tree }
      {
        {
          <color:black>Title:</color> | "          "
          First Names: | { "          " }
          <color:black>Title of Nobility:</color> | "          "
          Last Names: | { [Huber ×] | "   " }
          Gender: | "          "
          Date of Birth: | "          "
          Place of Birth: | "          "
          Date of Death: | "          "
          Place of Death: | "          "
          Professions: | { "          " }
          Places of Residence: | { "          " }
          Remarks: | "          "
          Must Match: | everything
          ────────────● | [ Search ]
        } | {
          <i>5 persons found</i>
          {SI
            {+ <b>Anna Huber ♪</b>
              <b>~* um 1850, Würzburg</b> }
            {+ Friedrich Huber
              ~* 1848 }
            {+ Johann Huber ♪
              ~* 1820, Würzburg
              † 1891, Hamburg }
            {+ Karl Huber
              ~* 1875, Hamburg }
            {+ Rosa Huber
              ~* 1877, Hamburg }
            .
            .
            .
            .
            .
            .
            .
            .
          }
        }
      }
    } | {^"Details"
      <color:black>Title:</color> | <color:gray><i>unknown
      First Names: | Anna, Maria
      <color:black>Title of Nobility:</color> | <color:gray><i>does not exist
      Last Names: | Huber
      Gender: | female
      Date of Birth: | um 1850
      Place of Birth: | Würzburg
      Date of Death: | <color:gray><i>unknown
      Place of Death: | <color:gray><i>unknown
      Professions: | Näherin, Wäscherin
      Places of Residence: | Würzburg, 1850 bis 1870
      . | Hamburg, um 1871
      Remarks: | Erzählte gern von
      . | ihrer Kindheit am Main.
      . | .
      [▶ Listen] | .
      {+
        {
          {+
            .
            .
            <
            .
            .
          } | {
            .
            .
            <color:white>mmmmmmmmm</color><color:gray><i>Picture</i></color><color:white>mmmmmmmmmm</color>
            .
            .
          } | {+
            .
            .
            >
            .
            .
          }
        }
        { [     Open     ] | <i>2 / 3</i> | [Show in Folder] }
      } | .
    }
  }
  { [▶] | [« 10 s] | [10 s »] | ─────●────────────── | 12:34 / 45:10 | [−] | 1.25× | [+] | [<u>Johann Huber</u>] }
}
@endsalt
```

- **Search:** every field is one Detail; an empty field is ignored ([REQ 0027](requirements/req_0027.md), [REQ 0016](requirements/req_0016.md)). Beside the fields, and over the whole height of the tab, stand the Persons found by the last search, a list with one card below the other, below their number. They are sorted by the last name and then the first name on the card, as German sorts them, with cards without a last name, or without a first name, after those that have one, and by Person Id between equal names; the card of the selected Person is highlighted. The search runs with the button "Search", or with Enter in a field, not while something is typed; in a field of tags, Enter makes a tag of the text, and searches only if there is none. The fields and the Persons found stay as they are while another tab is open.
- **Gender:** a text field like the others, without suggestions; the text is searched for as it is written in the data, and "male" also finds "female", as the search looks for a text that is contained ([REQ 0016](requirements/req_0016.md)).
- **Tags:** first names, last names, professions and places of residence are tags, as first names are in the [Data Entry Tool](#main-window), without the check box "does not exist". A place of residence is its name only ([TDR 0009](issues/tdr_0009.md)). Text not made a tag yet becomes one when the search starts.
- **Must Match:** a slider that sets how many of the entries must match; every tag and every other filled field is one entry. Its steps are 1 to the number of entries, and it stands at the last one at first, named "everything"; at a lower one the text beside it says the number, e.g. "at least 2 of 3". At the last step it stays there when an entry is added or removed; at a lower step the number stays, as long as there are enough entries. With too few, everything must match until there are enough again, and the number then returns, unless the user moved the slider or no entry was left in between. With one entry or none, there is nothing to choose, and the slider is disabled; a search without any entry finds every Person.
- **Nothing searched or selected yet:** after a Data Folder was opened, the tab Search is open with empty fields, the focus in the first of them, and no Persons found, and no Person is selected.

#### Tab Relations
```plantuml
@startsalt
{+
  {* File | Help }
  { [<] | [>] | <b>Anna Huber </b> }
  {
    {
      {/ Search | <b>Relations </b> | Family Tree }
      {S
        { . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | {+ Johann Huber ♪
            ~* 1820, Würzburg
            † 1891, Hamburg } | {+ Luise Weber
            ~* 1824, Bamberg } }
        { . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | <i>↓ Tochter</i> | . | . | . | . | . | . | <i>↑ Mutter</i> }
        .
        {
          {+ Georg Schmidt
            ~* um 1845 } | <i>← verheiratet, 1872</i> | . | <i>← Brieffreundin</i> | {+ Marie Roth
            ~* 1851, Fürth }
          . | . | {+ <b>Anna Huber ♪</b>
            <b>~* um 1850, Würzburg</b> } | <i>→ Patin</i> | .
          {+ Rosa Roth
            ~* 1852 } | <i>→ Patin</i> | . | <i>→ Schwager</i> | {+ Emil Lang
            ~* 1849 }
        }
        .
        { . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | <i>↓ Sohn</i> }
        { . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | {+ Karl Huber
            ~* 1875, Hamburg } }
        .
        .
        .
      }
    } | {^"Details"
      <color:black>Title:</color> | <color:gray><i>unknown
      First Names: | Anna, Maria
      <color:black>Title of Nobility:</color> | <color:gray><i>does not exist
      Last Names: | Huber
      Gender: | female
      Date of Birth: | um 1850
      Place of Birth: | Würzburg
      Date of Death: | <color:gray><i>unknown
      Place of Death: | <color:gray><i>unknown
      Professions: | Näherin, Wäscherin
      Places of Residence: | Würzburg, 1850 bis 1870
      . | Hamburg, um 1871
      Remarks: | Erzählte gern von
      . | ihrer Kindheit am Main.
      . | .
      [▶ Listen] | .
      {+
        {
          {+
            .
            .
            <
            .
            .
          } | {
            .
            .
            <color:white>mmmmmmmmm</color><color:gray><i>Picture</i></color><color:white>mmmmmmmmmm</color>
            .
            .
          } | {+
            .
            .
            >
            .
            .
          }
        }
        { [     Open     ] | <i>2 / 3</i> | [Show in Folder] }
      } | .
    }
  }
  { [▶] | [« 10 s] | [10 s »] | ─────●────────────── | 12:34 / 45:10 | [−] | 1.25× | [+] | [<u>Johann Huber</u>] }
}
@endsalt
```

- **Relations:** only Relations as they are in the Relations File, nothing derived ([REQ 0060](requirements/req_0060.md)). The selected Person is in the center, highlighted. In a row above are the Persons they are Strictly Lower than, in a row below those they are Strictly Higher than, both centered on the selected Person. The Persons they have an Unrestricted Relation to stand in a column on each side, by turns in the right and in the left one, in the order the Library returns the Relations. There are no headings. The rows and columns never wrap; what does not fit is reached by scrolling, sideways and up and down, all of it together, and the selected Person starts in the middle of the tab whenever another Person is selected. If a card with the focus selects its Person, the focus goes on to the card of the selected Person.
- **Lines:** one line per Relation between the selected Person and the card of the other, with an arrow from the first Person to the second; several Relations to the same Person are parallel lines. No line crosses another or runs through a card: a line leaves the selected card straight, between the two columns, fans out in the free space in front of the other cards, and ends in a straight piece in front of its card, with its text and its arrow. The lines of a side keep the order of their cards. The wireframe shows only their texts.
- **Relationship:** the Relationship and the dates of a Relation stand as they are written on its line, near the card of the other Person; no words are put around them, as the arrow already shows that the Relationship says what the second Person is to the first ([OQ 0036](open_questions.md)). A dash stands between the start and the end, and in front of an end without a start, e.g. "verheiratet, 1872 – 1890" or "– 1890".

#### Tab Family Tree
```plantuml
@startsalt
{+
  {* File | Help }
  { [<] | [>] | <b>Anna Huber </b> }
  {
    {
      {/ Search | Relations | <b>Family Tree </b> }
      { Distance: | "1  " }
      {S
        { . | . | . | . | . | {+ Johann Huber ♪
            ~* 1820, Würzburg
            † 1891, Hamburg } | {+ Luise Weber
            ~* 1824, Bamberg } | . | . | . | . }
        { . | . | . | . | . | . | ● | . | . | . | . }
        { . | . | {+ Georg Schmidt
            ~* um 1845 } | {+ <b>Anna Huber ♪</b>
            <b>~* um 1850, Würzburg</b> } | {+ Friedrich Huber
            ~* 1848 } | . | . | . | . | . | . }
        { . | . | . | ● | . | . | . | . | . | . | . }
        { . | . | {+ Karl Huber
            ~* 1875, Hamburg } | {+ Rosa Huber
            ~* 1877, Hamburg } | . | . | . | . | . | . | . }
        .
        .
        .
        .
        .
        .
        .
        .
      }
    } | {^"Details"
      <color:black>Title:</color> | <color:gray><i>unknown
      First Names: | Anna, Maria
      <color:black>Title of Nobility:</color> | <color:gray><i>does not exist
      Last Names: | Huber
      Gender: | female
      Date of Birth: | um 1850
      Place of Birth: | Würzburg
      Date of Death: | <color:gray><i>unknown
      Place of Death: | <color:gray><i>unknown
      Professions: | Näherin, Wäscherin
      Places of Residence: | Würzburg, 1850 bis 1870
      . | Hamburg, um 1871
      Remarks: | Erzählte gern von
      . | ihrer Kindheit am Main.
      . | .
      [▶ Listen] | .
      {+
        {
          {+
            .
            .
            <
            .
            .
          } | {
            .
            .
            <color:white>mmmmmmmmm</color><color:gray><i>Picture</i></color><color:white>mmmmmmmmmm</color>
            .
            .
          } | {+
            .
            .
            >
            .
            .
          }
        }
        { [     Open     ] | <i>2 / 3</i> | [Show in Folder] }
      } | .
    }
  }
  { [▶] | [« 10 s] | [10 s »] | ─────●────────────── | 12:34 / 45:10 | [−] | 1.25× | [+] | [<u>Johann Huber</u>] }
}
@endsalt
```

- **Viewport:** the selected Person and the Families of their Family Tree up to the Distance, drawn as [ADR 0044](decisions/adr_0044.md) describes, every Person as a card, the selected one highlighted ([REQ 0029](requirements/req_0029.md)). The lines are drawn in the color of the text; the wireframe shows only a dot where a family line is joined. Above the viewport stands the field "Distance:", a number that starts at 1, stays when another Person is selected, and goes back to 1 when another Data Folder is opened. A typed number takes effect with Enter or when the field loses the focus, the arrows beside it and the keys Up and Down at once; a Distance larger than the family shows everything. While nobody is selected, the viewport is empty, and the field can still be changed. If a card with the focus selects its Person, the focus goes on to the card of the selected Person once the new Family Tree is shown.
- **Moving around:** dragging with the left mouse button anywhere in the viewport moves the Family Tree, also when the drag starts on a card; a click without moving selects the Person of the card. The scroll bars move it too. The mouse wheel, and Ctrl and plus or minus, zoom around the mouse pointer or the center. At first, and whenever another Person is selected or the Distance changes, the selected Person stands in the middle of the viewport, as far as the edges of the Family Tree allow; in a direction in which the whole Family Tree fits into the viewport, the Family Tree stands in its middle instead; the zoom stays as the family member left it, and goes back to the size of the cards in the tab Relations when another Data Folder is opened. Zooming in goes no further than that size; zooming out no further than the whole Family Tree fits. Tab goes from the field "Distance:" to the cards, Generation by Generation from the top, each from left to right.
- **While it is computed:** a new Family Tree can take a moment. Until it is ready, the one before stays as it is and can be used, or nothing is shown if there was none.

#### Around the Tabs
What every wireframe of the main window shows besides its tab:

- **Notice:** a line below the menu with a yellow background and outline, so that it is clear what × closes ([REQ 0058](requirements/req_0058.md#the-color-of-a-warning)), shown after a Data Folder was opened with warnings until × closes it or another Data Folder is opened. "Show …" opens the window [Warnings](#warnings).
- **Tabs:** Search, Relations and Family Tree share the space beside the Details. Every tab is as high as the Details, down to the player. Selecting a Person does not change the tab, so the family member can click through the Persons found while the Details show one after the other.
- **Back and Forward:** go through the Persons selected before, like the pages of a web browser (Alt+Left and Alt+Right), and leave the tab as it is. Beside them stands the name of the selected Person; one that does not fit ends in "…", and the tooltip shows all of it.
- **Details:** every Detail of the selected Person, from the top whenever another Person is selected. A Place of Residence stands on a line of its own with its dates, e.g. "Hamburg, 1850 to 1870", or "Hamburg, to 1870" without a start. An unknown one shows "unknown" in grey, one known not to exist shows "does not exist" in grey ([REQ 0028](requirements/req_0028.md), [REQ 0050](requirements/req_0050.md)).
- **Pictures:** the Pictures of the selected Person stand below the Details, one at a time, the first one whenever another Person is selected ([REQ 0048](requirements/req_0048.md)). A Picture is as wide as the Details, and as high as that width allows without distorting it, at most half the height of the Details; the Details scroll above it. "<" and ">" lie over the left and the right edge of the Picture, as high as the Picture, half transparent, and show only while the mouse is over the Picture or one of them has the focus; below the Picture stands which one it is, e.g. "2 / 3", and its file name is its tooltip, and "<" and ">" have tooltips that name what they do. ">" goes from the last Picture to the first, and "<" from the first to the last; a Person with a single Picture has neither. Beside the number, two buttons of the same width: "Open" opens the Picture with the program the operating system uses for pictures, and "Show in Folder" opens the folder the Picture lies in, the Person Folder or a folder within it, in the file manager of the operating system. A Person without Pictures shows no box at all. A file that cannot be shown, e.g. as it was deleted after opening or is damaged, shows the text "The picture could not be shown." in its place, and the buttons work as before.
- **Listen:** "▶ Listen" stands below the Details of a selected Person who has a Recording, and is missing for one without; their cards show "♪" at the end of the first line, so that the family member sees in the Family Tree whose story can be heard, selects them there, and starts it ([REQ 0012](requirements/req_0012.md)). It starts the Recording of the selected Person from the beginning in the player, in place of whatever the player held before.
- **Player:** a bar below all other parts, so that it stays in reach while the family member walks on, and empty until a Recording is started: then its buttons and its slider are disabled, the time is "0:00 / 0:00", and no name is shown, so that nothing moves when the first Recording starts. It belongs to the Recording that was started last, not to the selected Person: selecting another Person does not interrupt it, and the bar shows the name of whose Recording it is, as a link that selects that Person again. "▶" plays and becomes "⏸", which pauses; "« 10 s" and "10 s »" jump 10 seconds back and forward. The media keys of the keyboard do the same wherever the focus is: Play/Pause plays and pauses, the keys for the previous and the next track jump back and forward. The slider shows where the Recording stands and jumps to where it is dragged or clicked; it is a control like the buttons, not a field that holds a value, so it has no label and is reached with Tab, with the time played and the whole length beside it. "−" and "+" make it slower and faster, in the steps 0.5×, 0.75×, 1×, 1.25×, 1.5× and 2×, with the speed between them. It has no volume control: it plays as loud as the Recording is, and the volume of the operating system sets how loud that is. At the end the Recording stops, and "▶" plays it again from the beginning. A Recording that cannot be played shows "The recording could not be played." in place of the slider. Every button that shows only a sign, and the name, has a tooltip that says what it does. Opening another Data Folder empties the player.

### Warnings
Scenarios: [Seeing what conflicts](features/ftr_0001.md#seeing-what-conflicts), [Closing while the warnings are shown](features/ftr_0001.md#closing-while-the-warnings-are-shown), [A malformed Person File](features/ftr_0001.md#a-malformed-person-file)

```plantuml
@startsalt
{+
  {
    {SI
      <b>1_Anna_Huber/data.json</b>
      2_Karl_Huber/portrait.png
      relations.csv
      .
      .
    } | {SI
      [WARN] FT_Continue   answer to PARSE_PERSON_FILE 1_Anna_Huber/data.json
      .   STEP 2 steps
      .   [WARN] ParsePersonFile   1_Anna_Huber/data.json
      .      WARNING 1_Anna_Huber/data.json: unknown key "Beruf", ignored
      .
    }
  }
  { [ Close ] }
}
@endsalt
```

- **List:** one entry per Question that returned warnings while the Data Folder was opened, or that failed, with the path the Question asked about, in the Data Folder. The first one is selected.
- **Trace:** the Trace of the selected Question, exactly as the Library wrote it, in English.
- **Not blocking:** the window stays open beside the Main Window, and is closed when another Data Folder is opened, or the Main Window is closed, which ends the Browsing Application.

### Messages
<!-- The message boxes of the application: warnings, errors and questions to the user, with their text, in the original language if the texts are translated. What happens after the user answers is told by the scenario. -->
In the texts, FOLDER is the Data Folder the user chose, and VERSION the version of Qt the Browsing Application runs with. "Show …" opens the window [Warnings](#warnings) for the Data Folder that was not opened; its list ends with the Question that failed, if one did. A message without anything to show has no "Show …". The Data Folder that was open before stays open, with the selected Person, the search and the notice, until another one is opened.

| Message | Shown when | Text | Buttons | Scenario |
| ---: | :--- | :--- | :--- | :--- |
| Data Folder Not Readable | the Data Folder cannot be listed, e.g. it was deleted or may not be read | The folder "FOLDER" could not be read. Check that it exists and that you may open it. | Show …, OK | [A folder that cannot be read](features/ftr_0001.md#a-folder-that-cannot-be-read) |
| Conflicting Relations | the Generations conflict | The relations in "FOLDER" contradict each other, e.g. a person is their own ancestor. The folder was not opened. | Show …, OK | [Conflicting Generations](features/ftr_0001.md#conflicting-generations), [Seeing what conflicts](features/ftr_0001.md#seeing-what-conflicts) |
| No Persons | the Data Folder was read, but holds no Person, whether with warnings or without | No persons were found in "FOLDER". Choose the folder that holds the folders of the persons. | Show …, Choose Another Folder …, OK | [A folder without Persons](features/ftr_0001.md#a-folder-without-persons), [Keeping the open Data Folder](features/ftr_0001.md#keeping-the-open-data-folder) |
| Opening Failed | opening fails for any other reason, e.g. no memory is left | The folder "FOLDER" could not be opened. | Show …, OK | none, as a user cannot bring it about |
| About | Help, About … | This program uses:<br>- Qt VERSION, under the GNU Lesser General Public License, version 3<br>- on Windows, FFmpeg, under the GNU Lesser General Public License, version 2.1 or later<br>- on Windows, the Microsoft Visual C++ Runtime, under the Microsoft Software License Terms<br><br>See the "licenses" folder for more details. | OK | [The Runtime Dependencies of the Browsing Application](features/ftr_0001.md#the-runtime-dependencies-of-the-browsing-application) |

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
