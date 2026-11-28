# Open Questions
Questions about the project that are not answered yet. Once a question is answered, record the answer where it belongs, for example in a REQ or the vision, and move the question to Answered.

## Open
<!-- One entry per question, with the next ID after the highest one in this document, Open and Answered together. -->
<!-- TEMPLATE
- **OQ 0001** QUESTION
-->
- **OQ 0006** (stretch goal) Sensitive Details are kept in a separate Data Folder and combined with the openly shared one by the Library. How does the Library find which Person in one Data Folder is the same as a Person in another? Which value wins if both describe the same Detail?
- **OQ 0007** (stretch goal) Data Sets are expected to diverge, so the same Person Id can mean different Persons in different Data Folders. How does the Library tell them apart when the Data Folders are combined?
- **OQ 0020** How does the Browsing Application place the boxes of the Persons within their rows of the Family Tree? Investigated by [SPK 0001](spikes/spk_0001.md).
- **OQ 0021** [REQ 0045](requirements/req_0045.md) puts all Parents of a Child in the same Generation without exception, and [REQ 0047](requirements/req_0047.md) refuses the whole Data Folder if that cannot be met. Correct data can contradict it, also without any blood relation: D is the Child of A and B, E the Child of B and C, and F the Child of C and D, so a man has a Child with the daughter of his partner. Uncle and niece, or cousins of different Generations, are further cases, and the larger the Data Set, the likelier one becomes. Should the same Generation for the Parents of a Child give way where it cannot be met, and how does the Family Tree then show such a Family?
- **OQ 0022** A [Family](glossary.md#family) is all Parents of a Child with all Children they have in common, so a Child with birth Parents and adoptive Parents is drawn under a Family of all its Parents: if E is the Child of A and B, F the Child of A, B, C and D, and G the Child of C and D, the Families are A and B with E and F, A, B, C and D with F, and C and D with F and G. Intuitively, F belongs to the Family of each couple, A and B, and C and D, and to no Family of all four. The data does not say which Parents belong together; only the free text of the Relationship does, e.g. "Adoptivvater". Should the data say it, e.g. through a Relation Type for adoption? Or could the Unrestricted Relations hint at it, e.g. a marriage between A and B and one between C and D, so that the Library groups the Parents of a Child by them?
- **OQ 0024** The Vision answers the risk of memory errors with sanitizers, which only see the paths the tests run. Can a static analysis, e.g. Frama-C, prove for every possible content of the Person Files and the Relations File that reading them causes no undefined behavior in the Library? Investigated by [SPK 0002](spikes/spk_0002.md).
- **OQ 0025** Continuous integration builds Linux in Debug and Windows in Release, so a clang-tidy warning that only appears without the asserts, e.g. one of the static analyzer, is first reported by the Windows job, which is slower and cannot be reproduced locally on Linux. Should the Linux job also build the Library in Release with clang-tidy?
- **OQ 0026** How many of the filled search fields must match for the search of the Browsing Application to list a Person: all of them, at least one, or a number the user chooses? `FT_Search` takes the minimum from the Application, and the scenarios of [FTR 0002](features/ftr_0002.md) hold with each of these; the end-to-end tests search with a minimum of one. To be settled in the work package Browsing Basics.
- **OQ 0027** How does the Browsing Application show the Relations of a Person and their Parents, Children, Siblings and Partners? It is a goal of the [vision](vision.md#must-have-mvp) without a feature yet: [REQ 0017](requirements/req_0017.md) to [REQ 0020](requirements/req_0020.md) and their queries in the Library exist, but no FTR says what the user sees, e.g. a list beside the Details or the Family Tree alone. The answer becomes a new FTR with Scenarios, before the work package Browsing Basics is designed.

- **OQ 0030** A Place of Residence has a name, a start date and an end date, each of which may be missing or an empty text in a Person File. The Data Entry Tool keeps both as they are, but offers no way to mark a single part as known not to exist, e.g. a Place of Residence whose end date is known not to exist because the Person lived there until their death, and the Browsing Application has no way yet to show the difference. Should the parts of a Place of Residence be told apart like Details, and how would the data collector enter that?

- **OQ 0029** Do the Applications write a log file, e.g. so that a data collector who reports a problem can send it along? If so, where is it written, what does it look like, what does it hold besides the version of the Application, e.g. the Trace of the Library, and how long is it kept? The menu "Hilfe" of the Data Entry Tool does not show its version, on the assumption that the log file holds it. The Data Entry Tool does not use the Library, so it has no Trace: what would it log, e.g. the commands it ran and the files it opened and saved, without the private Details of the family?

- **OQ 0031** The program in the Windows artifact probably needs the Visual C++ runtime of Microsoft, and `windeployqt` may only add its installer. Does the Data Entry Tool start on a computer without Qt and without this runtime? If not, does the artifact bundle the runtime, or does the [README](../README.md) tell the user to install it?

- **OQ 0032** What does the data collector use Save As of the Data Entry Tool for? Saved into another Person Folder, the references to the Media stay as they are, so the Media are missing there. The old Person File stays too, so within one Data Folder the warning Person Id Already Used always appears. Should Save As go, warn that the Media stay behind, or copy them, as the [vision](vision.md#could-have-stretch) plans it for the Media as a stretch goal?

## Answered
<!-- Answered questions with their ID unchanged, and a link to where the answer was recorded. -->
<!-- TEMPLATE
- **OQ 0001** QUESTION Answered in [REQ 0000](requirements/req_0000.md).
-->
- **OQ 0001** In which language do the Applications talk to their users? Answered in [REQ 0046](requirements/req_0046.md) and [REQ 0004](requirements/req_0004.md).
- **OQ 0002** Is the "Geschichtenstammbaum" a feature of its own? Answered in the [Vision](vision.md#should-have-target) and [REQ 0012](requirements/req_0012.md).
- **OQ 0003** Is the command line interface still a goal? Answered in [ADR 0035](decisions/adr_0035.md).
- **OQ 0004** Is the viewer for recorded Traces part of the product? Answered in the [Handover](workspace/handover.md#other).
- **OQ 0005** How many Persons will the real Data Set hold? Answered in the [Vision](vision.md#assumptions).
- **OQ 0008** (stretch goal) The same Person Id in two Person Folders of one Data Folder is an error in the data. What does the Library do with it? Answered in [REQ 0053](requirements/req_0053.md).
- **OQ 0009** What does the Library do with a Relation whose Relation Type is empty or unknown? Answered in [REQ 0008](requirements/req_0008.md).
- **OQ 0010** Is `relations_extra.csv` still used? Answered in the [Handover](workspace/handover.md#testing-notes) and the [Vision](vision.md#could-have-stretch).
- **OQ 0011** Are two Persons with an Unrestricted Relation Partners? Answered in the [Glossary](glossary.md#partner) and [REQ 0020](requirements/req_0020.md).
- **OQ 0012** How does a search compare a given Detail with the Details of a Person? Answered in [REQ 0016](requirements/req_0016.md).
- **OQ 0013** What Generation do Persons get that are not connected by any chain of Parents and Children? Answered in [REQ 0021](requirements/req_0021.md) and [REQ 0045](requirements/req_0045.md).
- **OQ 0014** How does the Format Version look in the future? Answered in the [Glossary](glossary.md#format-version) and [REQ 0002](requirements/req_0002.md).
- **OQ 0015** Should the Data Entry Tool create the Person Folder and copy the Media into it? Answered in the [Vision](vision.md#could-have-stretch).
- **OQ 0016** Should an Application let the data collector enter Relations? Answered in the [Vision](vision.md#could-have-stretch).
- **OQ 0017** Does a search ignore upper and lower case? Answered in [ADR 0031](decisions/adr_0031.md): not in the MVP; a search that forgives how a Detail was written is a stretch goal of the [Vision](vision.md#could-have-stretch).
- **OQ 0018** Which controls does the story player need beyond pausing and continuing? Left to the implementation, see the [Handover](workspace/handover.md#other).
- **OQ 0019** How does the Library tell steps, warnings and errors apart? Answered in [ADR 0008](decisions/adr_0008.md).
- **OQ 0023** Does the Library walk the Family Tree up to a Distance, as [REQ 0022](requirements/req_0022.md) and [ADR 0024](decisions/adr_0024.md) say, or does each Application walk it from Family to Family with `FT_GetFamilies` ([ADR 0023](decisions/adr_0023.md))? In an Application, the walk is a few lines with a set of the Persons already reached; in the Library, that set has to live in the caller's buffers, as the Context allocates nothing after its creation. In the Library, the walk is written and tested once, and every Application, also one of an integrator, gets the same Distance. Answered in [ADR 0024](decisions/adr_0024.md): the Library walks it, and returns only the Families; the Application collects the Persons from them and asks for their relative Generations.
- **OQ 0028** Mermaid has no diagram for wireframes. Which notation shows how the windows of the Applications look, in the features and decisions about the GUI? Answered in [SPK 0003](spikes/spk_0003.md) and [DEP 0009](dependencies/dep_0009.md): PlantUML Salt.
