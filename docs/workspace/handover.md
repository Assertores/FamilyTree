# Handover
Notes from writing the documentation that matter for implementing the source code and the tests, but do not fit into any of the other documents. Entries link to related documents where they exist.

## Implementation Order
<!-- The order in which features and components should be built, and what depends on what. -->
<!-- TEMPLATE
1. STEP, and why it comes at this point
-->
1. Continuous integration ([ADR 0015](../decisions/adr_0015.md)), because every later step relies on the checks catching mistakes ([ADR 0011](../decisions/adr_0011.md)). The CMake build, the clang-tidy configurations, the compiler flags, the sanitizers and `check.hpp` exist already; the source files of the Library are added to `library/CMakeLists.txt` as they are written.
2. Trace writer and `FT_Result`, because every other function of the Library reports through them ([ADR 0018](../decisions/adr_0018.md), [ADR 0008](../decisions/adr_0008.md)).
3. JSON and CSV parsers, because the Builder needs them, and they can be tested on strings alone.
4. Builder with its Questions and the Default Platform, because it is the only way into a Context ([ADR 0005](../decisions/adr_0005.md)). The question loop of the partial rewrite, `AskNextQuestion`, was a working model of it; it is described in the [Implementer's Notes](implementers_notes.md#library-skeleton).
5. Resolver: Parents, Children, Siblings, Partners, Families and Generations, including the detection of conflicting Generations ([REQ 0045](../requirements/req_0045.md), [REQ 0047](../requirements/req_0047.md)).
6. Queries, including the search and the Family Tree query ([ADR 0025](../decisions/adr_0025.md), [ADR 0024](../decisions/adr_0024.md)).
7. Data Entry Tool, before the Browsing Application, because the data collector can start recording the family with it while the rest is built.
8. Browsing Application, after [SPK 0001](../spikes/spk_0001.md) has settled the layout of the Family Tree.

## Pitfalls
<!-- Things that are easy to get wrong when implementing, e.g. subtle edge cases, misleading names, or behavior that looks like a bug but is intended. -->
<!-- TEMPLATE
- PITFALL
-->
- The original implementation assigned [Generations](../glossary.md#generation) by walking down from every Person without Parents, pushing each Child below its Parents, and then moving all Parents of a Child to the same Generation. Moving a Parent down can require moving their own ancestors and other descendants as well, so a single pass from the top is not enough. See [REQ 0045](../requirements/req_0045.md).
- The original implementation does not detect conflicting Generations and recurses until it runs out of stack. Two cases have to be detected ([REQ 0047](../requirements/req_0047.md)): a Person who is their own ancestor, and two Parents of the same Child where one is an ancestor of the other. When all Parents of a Child are merged into one node, both cases are a cycle. The recursion depth of the original also grows with the number of Generations, so an iterative algorithm is safer.
- The [Distance](../glossary.md#distance) of the [Family Tree](../glossary.md#family-tree) is counted on a graph in which every Family is a node and every Person is an edge between the Families they are a member of; a Person who is a Parent in several Families connects all of them. Starting from the Families of the selected Person at Distance 0, the walk goes from Family to Family, and collects all members of every Family it reaches. The earlier attempt counted Relations from Person to Person, which tore Families apart and showed Children with only one Parent.
- The Format Version of the existing data is the UUID `3B5589D2-D9AF-40A8-BC40-574DAB6FFC57`. It is replaced by a new Format Version in which "Remarks" is an array with one string per line ([REQ 0003](../requirements/req_0003.md)); its UUID is `1F10B769-08DE-442F-85BA-737B7F2B4803` ([ADR 0016](../decisions/adr_0016.md)). The Library only supports the new one. The Person Files the data collector has written so far are converted once, by hand or with a small script: the remark split into lines, and the new UUID.
- The original JSON parser does not decode escape sequences: it reads from one quotation mark to the next. A `\n` came back as a backslash and an `n`, and a `\"` ended the string early and broke the rest of the file. The new parser decodes `\"`, `\\`, `\/`, `\b`, `\f`, `\n`, `\r`, `\t` and `\uXXXX`, including surrogate pairs, into UTF-8 ([REQ 0009](../requirements/req_0009.md)).
- The answers to Questions point to memory of the Application. The Library copies what it needs before `FT_Continue` returns ([ADR 0005](../decisions/adr_0005.md)); keeping a pointer into an answer is a use after free waiting to happen.
- Views are `const` pointers into the Context ([ADR 0025](../decisions/adr_0025.md)). Nothing may write through them, and the Context may not be reallocated after creation, or every view an Application holds becomes invalid.
- The Library uses the Person Id of the Person File everywhere, and never assigns ids of its own, unlike the original implementation, which gave every Person a new id. Person Ids need not be consecutive, so looking a Person up needs an index built at creation, e.g. the Persons sorted by Person Id and a binary search ([ADR 0020](../decisions/adr_0020.md)).
- The source files in `library/src/` and `applications/data_entry/src/person_file_document.cpp` are stubs from step 6: every function of the Library returns `FT_ERROR_NOT_SUPPORTED`, and `PersonFileDocument` reads and writes nothing. Each work package replaces the stubs of its functions. The stub files of the Library hold a `NOLINTBEGIN(readability-non-const-parameter)` block, because a stub writes none of its output parameters; it goes away with the last stub of the file.
- Two tests of the Data Entry Tool, `RefusesAPersonFileOfAnotherFormatVersion` and `RefusesAMalformedPersonFile`, already pass against the stubs, because a stub refuses every file. They are no evidence that anything works yet.

## Testing Notes
<!-- Details needed for writing tests that the scenarios do not cover, e.g. required test data, hard to reproduce states, or external systems that need to be mocked. -->
<!-- TEMPLATE
- NOTE
-->
- The example data of the original implementation is in `tests/data/example/`, in the current Format Versions of [ADR 0016](../decisions/adr_0016.md): the same 18 Persons and the same Parents and Children, with Person Files and a Relations File that each cover other edge cases. It loads with warnings, which are all intended. The Generations run from 0 to 7; Melody (10) is two Generations below her Parents and Mary (12) four, because a Child of theirs has a deeper second Parent ([REQ 0045](../requirements/req_0045.md)).

| Data File | Edge Cases |
| ---: | :--- |
| `1_Philippa_Perry` | every Detail; the unknown key `death` instead of `DateOfDeath`, a warning, and the date of death missing ([REQ 0005](../requirements/req_0005.md)); a Recording and a Picture |
| `2_Katy_Santos` | the whole Person File on one line; four first names |
| `3_Pippa_Ross` | dates and places as free text, e.g. "zwischen 1795 und 1800" ([REQ 0009](../requirements/req_0009.md)) |
| `4_Constance_Houghton` | an empty title of nobility, empty lists of professions, Places of Residence and remarks ([REQ 0050](../requirements/req_0050.md)); no date of birth |
| `5_Bethany_Barnes` | Windows line endings; "Id" first and "Version" last |
| `6_Paige_Ruiz` | the escape sequences `\"`, `\\`, `\/`, `\t`, `ä` and a surrogate pair ([REQ 0009](../requirements/req_0009.md)) |
| `7_Harmony_Valdez` | Greek, Polish, Cyrillic and an emoji, written directly as UTF-8 ([REQ 0010](../requirements/req_0010.md)) |
| `8_Megan_Christensen` | a Picture beside the Person File, one in the subfolder `Bilder/` with a space in its name, and a missing one, a warning ([REQ 0011](../requirements/req_0011.md), [REQ 0025](../requirements/req_0025.md)) |
| `9_Jodie_Mccarthy` | a missing Recording with an umlaut in its name, a warning |
| `10_Melody_Moran` | Places of Residence with only some of their keys, one without any, and the same place twice |
| `11_Maia_Salinas` | remarks with empty lines, a line of spaces and a very long line; a place with spaces around it |
| `12_Mary_Fleming` | keys with values of the wrong type, a string, a list, a number and `null`, each skipped with a warning ([REQ 0003](../requirements/req_0003.md)) |
| `13_Käthe Ball` | a Person Folder with an umlaut and a space in its name |
| `14_Leyla_Johns` | no last names; an empty text inside the list of first names |
| `15_Sara_Paul` | only "Version" and "Id" |
| `16_Kye_Hall` | an unknown key whose value nests objects, arrays, numbers, `true`, `false` and `null`, a warning; blank lines and unusual whitespace |
| `17_Ellis_Diaz` | an empty list of Pictures and no Recording |
| `18_Lee_Snyder` | hyphens and apostrophes in names; every Detail filled in |
| `relations.csv` | Strictly Higher Relations among the Strictly Lower ones; a row with only three columns, and one with an empty Relationship ([REQ 0007](../requirements/req_0007.md)); quoted fields with a comma and with doubled quotation marks; the Relation Types `Patenschaft` and an empty one, warnings ([REQ 0008](../requirements/req_0008.md)); a Relation to the unknown Person Id 99, a warning; an Unrestricted Relation across seven Generations; the row `3,4,Unrestricted,Marriage,…` twice, a duplicate left out with a warning ([REQ 0055](../requirements/req_0055.md)) |

- The other Data Folders in `tests/data/` belong to the end-to-end tests. Each is small on purpose and holds only what its scenarios need, so a test that needs more gets a Data Folder of its own instead of extending one. `family_tree/` is shared by the four scenarios of [FTR 0004](../features/ftr_0004.md); its test names the Persons by the letters of the scenarios. The Pictures and the Recording in `media/` are real files, a PNG and a second of silence as WAV, so that the Qt tests of the carousel and the story player can show and play them.
- Piping the output of `EndToEndTests` loses its end, as with the unit tests, because LeakSanitizer ends the process without flushing; use `stdbuf -oL` to see every result.

## Other
<!-- Anything else worth knowing before starting the implementation. -->
<!-- TEMPLATE
- NOTE
-->
- No requirement says how the Browsing Application shows a Detail that is known not to exist, e.g. "had no title of nobility" ([REQ 0050](../requirements/req_0050.md), [REQ 0052](../requirements/req_0052.md)); [REQ 0028](../requirements/req_0028.md) only tells entered Details from unknown ones. Settle it with the user before the work package of the Browsing Application.
- CMake passes clang-tidy its configuration explicitly, `library/.clang-tidy` for C and `.clang-tidy` for C++, and turns some checks off for test targets (`cmake/ClangTidy.cmake`). An editor running clangd looks for the nearest configuration file instead, so it may show the C checks of the Library for the C++ tests in `library/tests/`; the build is what counts.
- The Trace viewer of the original implementation is not ported: the Trace of [ADR 0018](../decisions/adr_0018.md) is readable text. The original implementation and the partial rewrite were removed from the repository; what the implementation still needs from them is in the [Implementer's Notes](implementers_notes.md).
- The feature records [FTR 0001](../features/ftr_0001.md) to [FTR 0009](../features/ftr_0009.md) were written during step 2, before the architecture. Their scenarios cover the normal cases only. Scenarios for errors, e.g. a Data Folder that cannot be opened because of conflicting Generations, or a missing Media file, are still missing: they waited for how steps, warnings and errors are told apart, which [ADR 0008](../decisions/adr_0008.md) has now decided. They can be written now.
- Left to the implementation, to be decided with the user when the work package comes up:
    - which controls the story player needs beyond pausing and continuing, e.g. jumping forward and back or a position bar, and whether a Recording keeps playing while the user moves to another Person in the Family Tree ([REQ 0012](../requirements/req_0012.md));
    - what the picture carousel does after the last Picture, e.g. start again with the first one ([REQ 0048](../requirements/req_0048.md)).
- Combining several Data Folders, e.g. to keep sensitive Details in a separate Data Folder, is a stretch goal, and how it works is still open. Worth keeping in mind when designing the Library: once Data Folders are combined, the Person Id of a Person File may no longer be unique ([OQ 0006 to 0008](../open_questions.md)).
- The workflow of the original implementation, `.github/workflows/cmake-multi-platform.yml`, is the starting point for continuous integration ([ADR 0015](../decisions/adr_0015.md)). Check that `windeployqt` picks up the plugins the Applications load at runtime: the platform plugin, the image formats for the picture carousel and the multimedia backend for the story player. Missing plugins only show on a computer without Qt, e.g. the data collector's.
- The German Qt translations, e.g. `qtbase_de.qm`, have to be bundled as well; otherwise the texts Qt brings itself, e.g. the buttons of standard dialogs, stay English ([REQ 0046](../requirements/req_0046.md)).
- Passing on the Applications with Qt is allowed by the LGPL, as long as ([DEP 0001](../dependencies/dep_0001.md)): the Qt libraries stay separate files, the license texts of the LGPL and GPL are included, the Applications say that they use Qt under the LGPL, e.g. in an About dialog, and the source code of the Qt version used stays available, e.g. as a kept copy of its source archive.
