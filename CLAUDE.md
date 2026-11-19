# CLAUDE.md

## Project
What this project is and why it exists is described in [docs/vision.md](docs/vision.md); its structure in [docs/architecture.md](docs/architecture.md); how the code is written in [docs/conventions.md](docs/conventions.md). The index of all documentation is [docs/README.md](docs/README.md).

## Workflow
Each step builds on the documents of the previous ones. Dependencies (DEP) are recorded whenever they become clear, open questions are collected throughout, and a spike (SPK) is run whenever an open question blocks progress, most often before step 2 and during step 3.

Steps 2 to 6 infer as many requirements as possible from the vision, and write as many tests as possible from them before any code exists. The gaps in the requirements that the implementation uncovers are closed in step 8, work package by work package.

| Step | Work | Skills |
| ---: | :--- | :--- |
| 1 | Vision | |
| 2 | Glossary, as many requirements as can be inferred from the vision, open questions | `/new-record`, `/check-requirements` |
| 3 | Architecture and ADRs | `/new-record` |
| 4 | Handover: review and complete [docs/workspace/handover.md](docs/workspace/handover.md) | |
| 5 | Unit tests from the requirements. The interfaces invented for them are collected in `docs/workspace/interface_draft.md` | `/requirements-to-tests` |
| 6 | Consolidation: the interface draft becomes new ADRs and stubs, then the draft is deleted. Open questions are addressed | `/new-record` |
| 7 | Implementer's notes: work packages and notes in [docs/workspace/implementers_notes.md](docs/workspace/implementers_notes.md) | `/foreman` |
| 8 | Implementation, one work package per session: settle the structure of the code with the user on an outline in `docs/workspace/` and record it in an ADR, close the gaps in the requirements the package uncovers with new records and their tests, clear up uncertainties with the user, then implement. The whole test suite runs, to catch side effects on finished packages | `/implement`, `/new-record`, `/check-requirements`, `/requirements-to-tests`, `/log-session` |
| 9 | Features, once the biggest uncertainties are cleared, during the implementation. Each new feature is added to the work packages that implement it | `/new-record`, `/check-scenarios` |
| 10 | End-to-end tests from the feature scenarios, once a feature is `Implemented` | `/scenarios-to-tests` |

`/check-docs` can be used at any step.

During steps 1 to 3, before a session ends, add to [docs/workspace/handover.md](docs/workspace/handover.md) what came up in the session that matters for the implementation but is not in the documents: pitfalls, testing details, the intended implementation order. Do not repeat what the documents already say.

Outlines live in `docs/workspace/outline_<part>.<extension>`: incomplete code that shows the structure of a part of the code before it is implemented. They are documents, not code, and are deleted once the code follows the ADR that records them.

Spike code lives in `spikes/spk_<number>/`. It is never part of the product, and the rules for tests do not apply to it. Its inputs and observed outputs can become test data. When a spike is `Concluded`, its findings become records with `/new-record`, and its open questions move to Answered with a link to the spike.

The tests are derived from the documentation. If a test looks wrong, do not change it to make the code pass: point it out, and fix the documentation first if that is where the error is.

When a document turns out to be out of date, point it out and suggest the update; do not quietly work around it.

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
- A record's meaning is never edited. A change is a new record that replaces the old one (`/new-record ... replaces <ID>`): REQ, ADR, FTR, DEP and SPK link both ways through `Replaced by` and `Replaces`. An FTR that is dropped without a successor gets the state `Rejected`. Replacements can split or merge records. TDRs, and SPKs while `In Progress`, are edited directly.
- A record is frozen once the user declares it final; until then it is edited directly. In a frozen record, what it says never changes, e.g. the Design section of an ADR or the Requirement Statement of a REQ. Always editable are the header, the hint comments, the See Also and Discussions sections, links to a replaced record, which may be pointed to its successor anywhere in the record, and spelling, grammar and formatting that keep the exact meaning. A clumsy sentence with only one sensible reading may be reworded with the user's agreement; a sentence that allows several readings is clarified in a Discussion entry, or by a replacement if the reading changes behavior.
- A frozen FTR may get new rows in its Requirements table, and, with the user's agreement, new scenarios that contradict neither its User Story nor its other scenarios. A new scenario is checked with `/check-scenarios <ID>`. It sets a `Done` FTR back to `Implemented` until its end-to-end test passes; if it needs new work, that work goes into the work packages as for a new feature.
- A record is replaced only when what it says changes, and the replacement is complete in itself: nobody needs to read the old record to know what holds. When only part of a record changes, it is split, so that the unchanged part becomes a record of its own and only the changed part is replaced.
- An ADR that adds a decision on top of another ADR without changing it extends it (`/new-record ... extends <ID>`): they link both ways through `Extends` and `Extended by`.
- A record holds one decision, requirement or feature: if its title needs an "and", it is two records.
- Requirement Statements use [RFC 2119](https://datatracker.ietf.org/doc/html/rfc2119) keywords and contain no definitions and no links. Terms are defined in [docs/glossary.md](docs/glossary.md).

## Writing Documentation
- Keep the `<!-- -->` hint comments in filled documents. Hints say what goes into a section, never why the section exists or what is done with it.
- Remove a `<!-- TEMPLATE` block once its section is filled, unless more entries are expected (e.g. table rows, Discussions).
- Never put anything containing `-->` inside an HTML comment, e.g. a Mermaid arrow: it closes the comment. Hide such templates in `<div hidden>` instead.
- Diagrams are Mermaid diagrams. Choose the kind by what the diagram shows: a sequence diagram for who does what in which order, an entity relationship or class diagram for the parts and what each of them holds, a state diagram for states and what changes them, and a flowchart only for a decision process or a pipeline that data passes through, in which every arrow means the same. The exception are the context, containers and components of the system: they are flowcharts in the style of C4 diagrams, with a label on every arrow, because Mermaid's C4 diagrams are unreadable.
- Use a table when entries share the same attributes, with the first column right-aligned. Use bullet points for single statements.
- Never skip heading levels.
- Dates are `YYYY-MM-DD`. `Last reviewed` changes only when someone deliberately confirms that the whole document is still correct, not on every edit.
- Examples (`<prefix>_0000.md`, and the example object page) describe the template itself, not a made-up system.
- Examples within a document, e.g. in a diagram or a sample Trace, use made-up data, not the project's own parts, so that they are not mistaken for its actual behavior and do not look out of date when those parts change.
- `e.g.` is followed by a few values, never the whole set. A closed set is written out without `e.g.`; an open set is described by what its members have in common.
- ADRs name parts by their role, not by identifiers in the code, unless the identifier is itself what is decided, e.g. a configuration key or a public interface.
- A document names only what it is about: its tables and diagrams hold only the parts it decides or describes. Other parts it touches get a link to their own document, not an entry.
- Link to related documents where they exist; do not force links that do not.
- READMEs only list links, each with a short description of the document type. Records are grouped by topic; dependencies by Runtime and Development.
