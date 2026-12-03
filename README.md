# Family Tree
<!-- What the product is and who it is for, in a few sentences, in the words of its users. -->
Family Tree keeps the history of your family readable for generations: its people, how they are related, their pictures and their recorded stories. The data lives in plain files that you can open without this program, one folder per person with a JSON file and its images and audio recordings, plus a CSV file of relations.

At its heart is a small C library that reads these files and answers questions about your family: who someone is, who their parents, children, siblings and partners are, and which generation they belong to. With the Data Entry Tool, you record the people of your family in a form, without writing these files by hand. With the Browsing Application, you search for them, read what is known about them, and go from one to the next along their relations.

## Installation
<!-- What a user needs before they start, and the steps to install or build the product, as commands they can copy. -->
### Windows
1. Copy the folder `FamilyTree-Windows`, which you get from the person who looks after the program, to a place of your choice.
2. Start `BrowsingApplication.exe` in it to explore your family, or `DataEntryTool.exe` to record it.

Keep all files of the folder together; the program needs them. Nothing else has to be installed.

### Building it yourself
You need clang, CMake 3.20 or newer, Ninja, and Qt 6.12 with its Linguist tools. From the root of the repository:
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DFT_SANITIZERS=OFF -DFT_CLANG_TIDY=OFF -DBUILD_TESTING=OFF
cmake --build build
build/applications/browsing/BrowsingApplication
build/applications/data_entry/DataEntryTool
```

## Usage
<!-- What users can do with the product: one subsection per feature that is `Implemented` or `Done`, with a short example. Features that are not implemented yet are left out. -->
Both programs are in German. The names of their menus, fields and buttons below are the ones they show.

### Opening the folder of your family
1. Start the Browsing Application and choose "Datenordner öffnen …" (Ctrl+O).
2. Choose the folder that holds the folders of the people and the file `relations.csv`.

The next time, the dialog starts at the folder you opened last. If a yellow line says "Nicht alles im Datenordner konnte gelesen werden.", something was left out; "Anzeigen …" shows in which files, and × closes the line.

### Searching for a person
1. In the tab "Suche", fill in what you remember, e.g. "Huber" in "Nachnamen". Part of a word is enough.
2. Choose "Suchen", or press Enter. Without any entry, everyone is found.
3. Click a person in the list to see everything that is known about them.

How the search works:
- **First names, last names, professions and places of residence:** press Enter after each one to enter several. The × removes one.
- **"Übereinstimmung":** every entry has to match ("alles"). If you are not sure about all of them, move the slider to the left, e.g. to "mindestens 2 von 3".

### Reading about a person
"Angaben" shows everything that is recorded about the selected person, as it was written. "unbekannt" means that nobody knows it, "gibt es nicht" that there was none, e.g. no title of nobility.

### Following the relations of a person
The tab "Beziehungen" shows the selected person in the middle, their parents above, their children below, and everyone else they have a relation to beside them. An arrow leads from the first person of a relation to the second, and its text says what the second person is to the first, e.g. "Mutter". In `relations.csv`, write it that way, too. Click a person to go on to them. "Zurück" and "Vorwärts", the arrows at the top (Alt+Left and Alt+Right), lead through the people you selected before.

### Seeing the family tree of a person
The tab "Stammbaum" shows the selected person with their families: each family as lines from the parents to their children, the older generations above. "Entfernung" says how far it reaches: 0 shows only the families the person belongs to, 1 also the families of those people, and so on. Drag with the mouse to move around, and zoom with the mouse wheel or Ctrl and plus or minus. Click a person to go on to them; the person you selected always stands in the middle.

### Looking at the pictures of a person
Below "Angaben" stand the pictures of the selected person, one at a time. Move the mouse over the picture and switch with "<" and ">". "Öffnen" opens the picture in the program your computer uses for pictures, and "Im Ordner zeigen" opens the folder it lies in.

### Listening to the story of a person
A "♪" after a name marks a person who has a recording, e.g. in the family tree. Select them and press "▶ Anhören". The recording plays in the bar at the bottom of the window and keeps playing while you go on to other people; click the name in the bar to go back to that person. "⏸" pauses, "« 10 s" and "10 s »" jump, and "−" and "+" change the speed. The media keys of your keyboard work too. How loud it plays is set by the volume of your computer.

### Entering a new person
1. Start the Data Entry Tool. It opens with an empty form; "Datei", "Neu" (Ctrl+N) gives you another one.
2. Enter a "Personen-ID", a whole number that no other person of your family has. Without it, the person cannot be saved.
3. Fill in what you know, in your own words, e.g. "um 1850" as a date of birth. Leave the rest empty: an empty field means that the Detail is unknown. If you know that there was none, e.g. no title of nobility, check "gibt es nicht" beside the field.
4. Choose "Datei", "Speichern" (Ctrl+S). The first time, you choose the folder of this person, e.g. `19_Anna_Huber` inside the folder of your family, or create it with the button for a new folder. The person is saved in it as `data.json`.
5. Once the person is saved, you can add their recording and pictures with "…" and "+ …". Copy these files into the folder of the person first.

How the fields work:
- **First names, last names and professions:** press Enter after each one. A double click changes one, the × removes it, and dragging changes the order.
- **Places of residence and pictures:** "+" adds a row, the × beside a row removes it, and dragging changes the order. A double click on a cell of a place of residence changes it. Any part of a place of residence may stay empty.
- **Keyboard:** Tab moves through the form. Alt and the underlined letter of a label jump to its field.

### Correcting a person
1. Choose "Datei", "Öffnen …" (Ctrl+O), and the `data.json` in the folder of the person.
2. Change what you want, e.g. add a date of death.
3. Choose "Datei", "Speichern". "Speichern unter …" (Ctrl+Shift+S) saves the person into another folder instead.

If you start a new person, open another one or close the window with unsaved changes, the program asks whether to save them ("Speichern"), discard them ("Verwerfen") or go back ("Abbrechen").

### Building your own application on the library
The library is plain C99 and needs nothing but a C compiler. Its whole interface is the header `library/include/family_tree/api.h`, and every function in it is documented there; the target `documentation` turns it into HTML in `build/documentation/html`, if Doxygen is installed:
```
cmake --build build --target documentation
```
`FT_Create` reads the folder of a family in one call. To read the files in your own way, e.g. from an archive, use `FT_StartCreate` and `FT_Continue`: the library asks for each folder and file, and you answer the questions you want to answer yourself and leave the rest to the library. The library only gives you the paths of the pictures and recordings, so you show and play them with whatever your application uses.

<!-- TEMPLATE
### FEATURE
What it does, and an example.
-->

## Troubleshooting
<!-- Problems users run into, e.g. from the error scenarios of the features or from questions users asked: how they recognize the problem, e.g. the exact error message, and what they can do about it themselves. -->
### The folder of the family is not opened
```
Der Ordner „/home/vater/Familie“ konnte nicht gelesen werden. Prüfen Sie, ob es ihn gibt und ob Sie ihn öffnen dürfen.
```
The folder was moved or deleted, or you may not read it. Check that it still exists, and its permissions.
```
In „/home/vater“ wurden keine Personen gefunden. Wählen Sie den Ordner, der die Ordner der Personen enthält.
```
Choose "Anderen Ordner wählen …" and the folder one level above the folders of the people. If it was the right one, "Anzeigen …" shows why none of them could be read.
```
Die Beziehungen in „/home/vater/Familie“ widersprechen sich, z. B. ist eine Person ihr eigener Vorfahre. Der Ordner wurde nicht geöffnet.
```
"Anzeigen …" names the IDs of the people in the relations that contradict each other, in English, in the last entry of the list. Correct these rows in `relations.csv`.
```
Der Ordner „/home/vater/Familie“ konnte nicht geöffnet werden.
```
Close other programs and try again, as the computer may have run out of memory. "Anzeigen …", if it is there, shows more.

### Not everything in the folder of the family could be read
```
Nicht alles im Datenordner konnte gelesen werden.
```
"Anzeigen …" lists the files concerned; the text beside the list, in English, says what is wrong with the selected one, in the lines with "WARNING". Common causes:
- **`data.json`:** it was damaged, e.g. by editing it by hand, has the ID of another person, was written by another version of the program, or holds a key the program does not know.
- **A picture or a recording:** it is missing in the folder of the person.
- **`relations.csv`:** it is missing, or names the ID of a person who does not exist. A person ID that is used twice is shown here, too.

### A person is not found
Upper and lower case have to be as they were written: "huber" does not find "Huber". If it still does not help, search without any entry: a person who is missing in that list could not be read, see above.

### The person ID is missing
```
Bitte geben Sie eine Personen-ID ein. Ohne sie kann die Person nicht gespeichert werden.
```
Enter a whole number in "Personen-ID" and save again.

### The person ID is already used
```
Die Personen-ID 7 wird schon von „7_Karl_Huber/data.json“ verwendet. Jede Person braucht eine eigene Personen-ID.
```
Another person in the same folder of your family has this ID. Choose "Abbrechen" and enter another one. "Trotzdem speichern" saves the person anyway, e.g. while you renumber several people; until every ID is used only once, only one of the two people is read.

### The folder already holds a person
```
„7_Karl_Huber/data.json“ gibt es schon. Beim Speichern wird die Person darin ersetzt.
```
Choose "Abbrechen", save again, and choose or create another folder. "Ersetzen" overwrites the person in that folder, who cannot be brought back.

### A picture or recording is not in the folder of the person
```
„hochzeit.jpg“ liegt nicht im Ordner „19_Anna_Huber“. Kopieren Sie die Datei zuerst in diesen Ordner und wählen Sie sie dann dort aus.
```
Copy the file into the folder of the person, or into a folder inside it, then choose the copy.

### The buttons for the recording and the pictures are grey
The person has not been saved yet, so there is no folder to look in. Save the person first.

### A file cannot be opened
```
„19_Anna_Huber/data.json“ konnte nicht gelesen werden. Prüfen Sie, ob Sie die Datei öffnen dürfen.
```
The file is missing, or you may not read it. Check that it still exists, and its permissions.
```
„19_Anna_Huber/data.json“ ist keine Personendatei und kann nicht geöffnet werden.
```
Either you chose another kind of file, or the file was damaged, e.g. by editing it by hand. A text editor shows its content; it has to be valid JSON in UTF-8, with a "Version" and an "Id".
```
„19_Anna_Huber/data.json“ wurde mit einer anderen Version des Programms geschrieben und kann nicht geöffnet werden.
```
Open the file with the version of the program it was written with.

### The person cannot be saved
```
„19_Anna_Huber/data.json“ konnte nicht gespeichert werden. Prüfen Sie, ob der Ordner beschreibbar ist und der Datenträger nicht voll ist. Ihre Eingaben sind noch im Formular.
```
Nothing you entered is lost. Make room on the disk, or choose another folder with "Speichern unter …".

### A picture or recording cannot be shown
```
Das Bild konnte nicht angezeigt werden.
Die Aufnahme konnte nicht abgespielt werden.
```
The file in the folder of the person is damaged, or is not a picture or a recording, e.g. a file that was renamed. Replace it with a working copy. A file that is missing is reported as described under "Not everything in the folder of the family could be read".

<!-- TEMPLATE
### PROBLEM, in a few words as the user sees it
```
THE EXACT ERROR MESSAGE, if there is one
```
What causes it, and the steps to solve it.
-->

## Limitations
<!-- What a user might expect and the product does not do: non-goals of the vision, and technical debt that users notice. -->
- The search tells upper and lower case apart. It finds a text that is contained in another, so "male" also finds "female".
- A place of residence is searched for by its name only, not by its dates.
- Pictures and recordings are not copied into the folder of the person; you copy them there yourself.
- Relations between people are not entered in the Data Entry Tool, but in the file `relations.csv`.
- There is no undo, except in the field you are typing in.
- There is no volume control; the volume of your computer sets how loud a recording plays.
- A single part of a place of residence, e.g. its end, cannot be marked as "gibt es nicht", only the places of residence as a whole. Write it as text instead, e.g. "bis zum Tod" as the end.
- A `data.json` written by hand gets another layout when it is saved, and if a key appears twice in it, only the last one is kept. A number with more than 15 digits that you added under a key of your own may be rounded.
- In the family tree, brothers and sisters can stand several rows apart, with their parents far above one of them, when their parents have no recorded parents of their own.
- When a name you typed after the others in the Data Entry Tool does not fit on the line any more, a click below the field is lost; click again.
<!-- TEMPLATE
- LIMITATION
-->
