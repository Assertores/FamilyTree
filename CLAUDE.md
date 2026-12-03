# CLAUDE.md

## Project
What this project is and why it exists is described in [docs/vision.md](docs/vision.md); its structure in [docs/architecture.md](docs/architecture.md); how the code is written in [docs/conventions.md](docs/conventions.md); how its graphical user interface looks and is operated in [docs/user_interface.md](docs/user_interface.md). The index of all documentation is [docs/README.md](docs/README.md). If [docs/workspace/status.md](docs/workspace/status.md) is filled, read it first: it says where the project stands and where to continue.

## Workflow
Each step builds on the documents of the previous ones. Dependencies (DEP) are recorded whenever they become clear, open questions are collected throughout: every question that comes up and is not answered right away goes under Open in [docs/open_questions.md](docs/open_questions.md), and a spike (SPK) is run whenever an open question, a TDR or an FTR needs an answer that only an experiment can give, most often before step 2 and during step 3.

Steps 2 to 6 infer as many requirements as possible from the vision, and write as many tests as possible from them before any code exists. The gaps in the requirements that the implementation uncovers are closed in step 8, work package by work package.

| Step | Work | Skills |
| ---: | :--- | :--- |
| 1 | Vision | |
| 2 | Glossary, as many requirements as can be inferred from the vision, including one for each measurable success criterion, open questions, and a feature for each goal of the vision. Only the features of the tier to be implemented first get their Scenarios; the others stay `Proposed` with their User Story | `/new-record`, `/check-requirements`, `/check-scenarios` |
| 3 | Architecture, ADRs, and the Principles of the user interface | `/new-record` |
| 4 | Handover: review and complete [docs/workspace/handover.md](docs/workspace/handover.md) | |
| 5 | Unit tests from the requirements. The interfaces invented for them are collected in `docs/workspace/interface_draft.md` | `/requirements-to-tests` |
| 6 | Consolidation: the interface draft becomes new ADRs and stubs, then the draft is deleted. Open questions are addressed | `/new-record` |
| 7 | Implementer's notes: work packages and notes in [docs/workspace/implementers_notes.md](docs/workspace/implementers_notes.md) | `/foreman` |
| 8 | Implementation, work package by work package: first a session that designs the package, then a new session that implements it | `/design-package`, `/implement`, `/new-record`, `/check-requirements`, `/requirements-to-tests`, `/log-session` |
| 9 | New features that come up during the implementation, and the Scenarios of the features of the next tier | `/new-record`, `/check-scenarios` |
| 10 | End-to-end tests from the feature scenarios, once a feature is `Implemented` | `/scenarios-to-tests` |
| 11 | Milestone, once a tier of the vision is implemented. The next tier continues with step 7 or 8 | `/milestone`, `/check-docs` |

`/check-docs` can be used at any step.

During steps 1 to 3, before a session ends, add to [docs/workspace/handover.md](docs/workspace/handover.md) what came up in the session that matters for the implementation but is not in the documents: pitfalls, testing details, the intended implementation order. Do not repeat what the documents already say.

Once the work packages exist, new work, e.g. a feature with Scenarios or technical debt with a Solution, goes into the scope of the packages that carry it, or into a new `Open` package placed after the packages it depends on. A `Done` package that gets new work goes back to `Open`.

The structure of the code is settled with the user on outlines in `docs/workspace/outline_<part>.<extension>`: incomplete code that shows the structure of a part before it is implemented. They are documents, not code, and are deleted at the end of the design, once the ADRs hold everything needed to rebuild them.

Spike code lives in `spikes/spk_<number>/`. It is never part of the product, and the rules for tests do not apply to it. Its inputs and observed outputs can become test data. A spike is created `Proposed`, started only by the user, and closed with `/conclude-spike`.

The tests are derived from the documentation. If a test looks wrong, do not change it to make the code pass: point it out, and fix the documentation first if that is where the error is.

When a document turns out to be out of date, point it out and suggest the update; do not quietly work around it.

## User Interface
- [docs/user_interface.md](docs/user_interface.md) is edited directly. Its Principles are written with the architecture; a window is designed with the user in the design of the first work package that builds it.
- It holds how the windows look and how they are operated. A rule for one window that the user can observe is a scenario of its feature, a rule for every window is a Principle that follows a REQ, and a rule about the data is a REQ.

## Records
| Prefix | Folder | Content |
| ---: | :--- | :--- |
| REQ | `docs/requirements/` | what the system must do or comply with |
| ADR | `docs/decisions/` | how and why parts of the system are built the way they are |
| FTR | `docs/features/` | user story, constraining requirements, Given/When/Then scenarios |
| DEP | `docs/dependencies/` | external software, Runtime or Development scope |
| TDR | `docs/issues/` | technical debt taken on knowingly |
| SPK | `docs/spikes/` | experiments that answer open questions: question, approach, findings |

- Create records with `/new-record`. `<prefix>_0000.md` is an example and `<prefix>_template.md` the template; neither is a real record.
- The states of a record are defined in its hint comment. A state is set only once the sections its template marks "Must be filled in" that state are filled, and it changes as soon as its definition no longer holds, e.g. a `Done` FTR that gets a new scenario goes back to `Implemented`. A record is in force unless it is `Rejected` or its `Replaced by` names another record.
- Linked records name each other both ways: `Replaces` and `Replaced by`, `Extends` and `Extended by`, `Raised by` of a SPK and `Investigated in` of a TDR or FTR.
- A record is edited directly until the user declares it final; then it is frozen. TDRs are never frozen; a SPK is frozen once it is `Concluded` or `Abandoned`. In a frozen record, what it says never changes, e.g. the Design section of an ADR or the Requirement Statement of a REQ. Always editable are the header, the hint comments, the See Also and Discussions sections, links to a replaced record, which may be pointed to its successor anywhere in the record, and spelling, grammar and formatting that keep the exact meaning. A clumsy sentence with only one sensible reading may be reworded with the user's agreement; a sentence that allows several readings is clarified in a Discussion entry, or by a replacement if the reading changes behavior.
- A frozen SPK may get new rows in its Consequences table. A frozen FTR may get new rows in its Requirements table, and, with the user's agreement, new scenarios that contradict neither its User Story nor its other scenarios, each checked with `/check-scenarios <ID>`.
- A change to what a frozen record says is a new record that replaces it (`/new-record ... replaces <ID>`), complete in itself: nobody needs to read the old record to know what holds. When only part of a record changes, it is split, so that the unchanged part becomes a record of its own and only the changed part is replaced. Several records can also be merged into one. An FTR that is dropped without a successor gets the state `Rejected` instead.
- An ADR that adds a decision on top of another ADR without changing it extends it (`/new-record ... extends <ID>`).
- A record holds one decision, requirement or feature: if its title needs an "and", it is two records.
- Requirement Statements use [RFC 2119](https://datatracker.ietf.org/doc/html/rfc2119) keywords and contain no definitions and no links. Terms are defined in [docs/glossary.md](docs/glossary.md).

## Writing Documentation
- Keep the `<!-- -->` hint comments in filled documents. Hints say what goes into a section, never why the section exists or what is done with it.
- Remove a `<!-- TEMPLATE` block once its section is filled, unless more entries are expected (e.g. table rows, Discussions), or the section is overwritten again later (e.g. the sections of [docs/workspace/status.md](docs/workspace/status.md)).
- Never put anything containing `-->` inside an HTML comment, e.g. a Mermaid arrow: it closes the comment. Hide such templates in `<div hidden>` instead.
- Diagrams are Mermaid diagrams. Choose the kind by what the diagram shows: a sequence diagram for who does what in which order, an entity relationship or class diagram for the parts and what each of them holds, a state diagram for states and what changes them, and a flowchart only for a decision process or a pipeline that data passes through, in which every arrow means the same. The exception are the context, containers and components of the system: they are flowcharts in the style of C4 diagrams, with a label on every arrow, because Mermaid's C4 diagrams are unreadable.
- Wireframes of the windows of the Applications are PlantUML Salt diagrams in `plantuml` code blocks, rendered locally ([DEP 0009](docs/dependencies/dep_0009.md)), because Mermaid has no wireframes.
- Use a table when entries share the same attributes and each attribute fits in a short cell, with the first column right-aligned. Use a subsection per entry when entries need paragraphs, lists or code, e.g. steps that differ from entry to entry. Use bullet points for single statements.
- Never skip heading levels.
- Dates are `YYYY-MM-DD`. `Last reviewed` changes only when someone deliberately confirms that the whole document is still correct, not on every edit.
- Examples never show the project's own parts, so that they are not mistaken for its actual behavior and do not look out of date when those parts change: the example records (`<prefix>_0000.md`) describe the template itself, and examples within a document, e.g. in a diagram or a sample Trace, use made-up data.
- `e.g.` is followed by a few values, never the whole set. A closed set is written out without `e.g.`; an open set is described by what its members have in common.
- ADRs name parts by their role, not by identifiers in the code, unless the identifier is itself what is decided, e.g. a configuration key or a public interface.
- A document names only what it is about: its tables and diagrams hold only the parts it decides or describes. Other parts it touches get a link to their own document, not an entry.
- Link to related documents where they exist; do not force links that do not.
- The READMEs in `docs/` only list links, each with a short description of the document type. Records are grouped by topic; dependencies by Runtime and Development. An entry of a record may end in notes of what will not change any more: the records that replaced it, the tier of the vision that delivered it, e.g. `(MVP)`, or `(rejected)`.
- The [README.md](README.md) at the root is for the users of the product: what it is, how to install and use it, what to do when something goes wrong, and its limits. It describes only what is implemented.
