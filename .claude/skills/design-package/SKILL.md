---
name: design-package
description: Prepares a work package from the implementer's notes for implementation. Reads everything related, settles the structure of the code with the user on an outline and records it in an ADR, settles the windows the package builds in the user interface document, clears up contradictions and uncertainties one question at a time, and closes gaps with new requirements and their tests. Writes no product code. Use when the user wants to design a work package, or before implementing one whose structure is not settled.
argument-hint: "[work package, optional]"
---

# Design Package

## 1. Pick the work package

1. Read `docs/workspace/implementers_notes.md`.
2. Take the work package from the arguments. Otherwise suggest the first package in the Work Packages table whose state is `Open` and whose dependencies are `Done`, and ask the user to confirm.

Designing changes neither the state of the package nor the state of its FTRs.

## 2. Read

- The package's row in the Work Packages table, its notes, and the General Notes.
- The Work Log entries of the packages it depends on, and earlier entries of this package.
- Every document in the package's scope, and the records under their `Extended by` and `Investigated in`; the architecture, the glossary, the conventions and the user interface.
- The package's tests, and the source code it builds on.
- Whether the package's tests already pass. If they all do, say so before anything else and ask which case it is:
    - the work was done by another package: run `/log-session` for this package, naming that package in the entry, and stop;
    - tests are missing, e.g. for requirements or features written since the package was planned: write them first, e.g. with `/requirements-to-tests`, and add them to the package's row;
    - the scope has grown: add the new records and their tests to the package's row.
- Skipped tests, in this package and in packages that are `Done`, whose open question is listed under Answered in `docs/open_questions.md`: their question was answered, so they are part of this package's work. Ask the user whether to bring them back.

## 3. Settle the structure

The user decides the ideas behind the structure of the code: which patterns, algorithms and responsibilities it is built from, e.g. "a mediator between the handlers", "a chain of responsibility", "a depth-first search over the tree". Not the code itself. The structure is settled on an outline, then recorded in an ADR. For every part of the package whose structure is not already given by the architecture or an ADR:

1. **Who starts.** Describe the problem the part has to solve, and ask the user whether they have an idea for its structure and want to sketch it first. A sketch can be in any form: rough code, pseudo-code, an earlier implementation as reference, or a few lines of description; it need not be complete or consistent. If the user sketches, wait for it. Otherwise write the first outline yourself, with one or two approaches and their trade-offs.
2. **Outline.** Write the outline into `docs/workspace/outline_<part>.<extension>`, in the language of the project, e.g. `outline_json_parser.c`. It holds only what the user decides: the parts, what each of them knows, and how they work together, e.g. the types and how they relate, the signatures between parts, the dispatch and the main loop. A line belongs in the outline only if changing it would change the structure. Leave everything else out instead of marking it, e.g. includes, framework macros, constructors, attributes, bodies that carry no structure, and what another document already settles, e.g. the layout and texts of a window or the rule of a REQ. Where several parts follow the same pattern, write out one and list the others. A `TODO` names in a few words what is missing, never how it works. The outline need not compile; pseudo-code is fine where syntax would only distract. A comment at its top names the parts, and what each of them knows and does not know. From a sketch of the user, keep its idea and make it consistent, and point out what it leaves open, e.g. a case it does not handle.
3. **Iterate.** The user reads the outline; change it until the structure is right. Questions about the structure come one at a time, as below. Small structural changes the user asks for go into the outline, not into code.
4. **ADR.** Record the settled outline as an ADR with `/new-record`. Its Design section gets the diagrams that show this structure best, chosen by what each one has to show, as `CLAUDE.md` describes under Writing Documentation. Often these are a sequence diagram of the parts working together on a made-up example, an entity relationship diagram of what each part holds, or a state diagram of a part with states, but use another kind wherever it fits better, e.g. a flowchart of a pipeline or a class diagram. Leave diagrams out only if they would show nothing the text does not. Its Context says where the idea came from, e.g. an earlier implementation.

## 4. Settle the windows

Only if the package builds or changes windows of a graphical user interface. If the Principles of `docs/user_interface.md` are still empty, settle them with the user first. Then, for every window the package builds that the document does not describe yet, or describes differently from what the package needs:

1. **Who starts.** Ask the user whether they want to sketch the window first, in any form, e.g. a drawing described in words or a screenshot of a similar program. If the user sketches, wait for it.
2. **Draft.** Write the window into `docs/user_interface.md` directly, as its template describes: the wireframe, the bullets, the line of scenarios, its place in the Window Map, and its messages. Start from the sketch of the user, and point out what it leaves open.
3. **Iterate.** The user reads the window; change it until it is right. Questions come one at a time, as below.
4. **Behavior.** Sort every rule the window brings, as `CLAUDE.md` describes under User Interface. A rule for this window that the user can observe and that no scenario tells yet becomes a new scenario of its feature, checked with `/check-scenarios <ID>`; for a frozen FTR only with the user's agreement. A rule for every window becomes a Principle, and a rule about the data a REQ; a missing REQ is a gap in the requirements, closed as below.

## 5. Settle the open points

Look for:

- tests that contradict each other, or contradict a requirement or ADR;
- tests, requirements or ADRs that are unclear or allow several readings;
- gaps in the requirements: behavior the package needs that no requirement covers;
- anything else you are unsure about.

Ask about them **one question at a time**: one question per message, with the context needed to answer it and, where possible, a suggested answer. Wait for the answer before asking the next question. Continue until nothing important is left open.

If an answer changes the documentation, e.g. a new design decision, a requirement that has to change, or a test that is wrong, suggest the change, e.g. a new ADR or a replacement record with `/new-record`, and make it only once the user agrees.

### Closing a gap in the requirements

A gap in the requirements is closed with a new REQ before any code is written for it:

1. Create the REQ with `/new-record`, and refine it with the user until they say it is settled. Do not continue before that.
2. Check it against the existing requirements with `/check-requirements <ID>`, and settle any finding with the user.
3. Write its tests with `/requirements-to-tests <ID>`. If that invents new interfaces, consolidate them with the user in this session (an ADR or the architecture), then delete `docs/workspace/interface_draft.md`.
4. Add the REQ and its tests to the package's row in the Work Packages table.

### Deferring a question

Some questions cannot be answered yet. If the user decides to postpone one, the tests that depend on it are deferred:

- Add the question under Open in `docs/open_questions.md`, unless it is already there.
- Mark each affected test as skipped with the test framework's skip mechanism, with a reason that names the open question by its ID, e.g. `OQ 0003`. Never delete or comment out a test.
- Only defer tests the user agreed to defer.

## 6. Finish

1. Compare each outline with its ADR. Where they differ, the ADR holds, because it was iterated on after the outline. What the outline holds and the ADR lacks, and the implementation could not rebuild without it, is a gap in the ADR: suggest the addition, or a replacement if the ADR is frozen, and make it once the user agrees.
2. Delete the outlines. If the design has to stop before it is finished, keep them and name them under Quirks in the Work Log entry.
3. Update the package's entry under Notes per Work Package with what the implementation needs and the records do not say, e.g. the order of the steps, which tests to make pass first, and pitfalls. Record the result only, not the ideas that were discarded.
4. Run `/log-session`.
5. Tell the user to run `/implement` in a new session, so that the implementation starts from the documents alone.
