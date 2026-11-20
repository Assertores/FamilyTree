---
name: conclude-spike
description: "Concludes a spike (SPK): settles its Outcome with the user, writes the records that follow from it, lists them under Consequences, writes the Solution into the TDRs that raised the spike, carries the result over to the features that raised it, moves its open questions to Answered and sets the spike to Concluded. Use when the user wants to conclude, close or finish a spike, or to carry its results over into the records."
argument-hint: "<SPK ID>"
---

# Conclude Spike

## 1. Read

1. The SPK from the arguments. If none is given, list the spikes that are `In Progress` and ask which one.
2. Everything under its `Raised by`: the TDRs, the FTRs, the open questions in `docs/open_questions.md`, and the records whose Discussions raised the question.
3. The records under its See Also and the records its Options name.

If the spike is `Proposed`, it has not run yet: say so and stop. If it is `Abandoned`, say so and stop. A `Concluded` spike that needs more records gets new rows in its Consequences through step 3 to 5, without step 2.

## 2. Settle the Outcome

1. If Findings or Options are empty, say what is missing and ask whether to fill them first from the conversation or the spike code, or to abandon the spike.
2. If the Outcome is empty, present the options with the recommendation and ask the user which one to take. Write the Outcome: the option chosen, who chose it on which date (`YYYY-MM-DD`), and why.
3. **Abandoned:** if the user stops the spike without an answer, write the reason into the Findings, set the state to `Abandoned`, and add to the Discussions of each TDR and FTR under `Raised by` that the spike was abandoned and why. Leave the open questions under Open, and add each new question the findings raise under Open, with a link to the spike. Stop here.

## 3. Plan the Consequences

From the Outcome, draw up the list of what changes, and ask the user to confirm it before writing anything:

- **Records:** each record to create, replace or extend, and each record that gets a note in its Discussions. Follow the rules of `/new-record` for whether a change is a replacement, a split or an extension.
- **TDRs:** for each TDR under `Raised by`, the text of its Solution: the strategy from the Outcome, with links to the spike and the new records. And its new state:
    - `Planned` by default, because the debt is only gone once the work is done: suggest the work packages that carry the work, as the Workflow in `CLAUDE.md` describes. If the Work Packages table in `docs/workspace/implementers_notes.md` is still empty, the state is `Analyzed` instead, and `/foreman` plans it later. If the sections a state needs are empty, keep the old state and name what is missing.
    - `Resolved` only if the user confirms that the debt is already gone, e.g. because the spike changed an input, and its Symptoms are checked. Symptoms the Outcome hands to another record, e.g. a new FTR, are gone once that record exists.
    - `Rejected` if the Outcome shows that it is no debt, or that it stays, with a Justification instead of a Solution.
- **FTRs:** for each FTR under `Raised by`, what the Outcome means for it:
    - It can be built: suggest Scenarios drawn from the Outcome, and the REQs they imply that its Requirements table does not name yet. Once the user settles them, they are checked with `/check-scenarios <ID>`, and the feature goes into the work packages as in step 5 of `/new-record`.
    - It cannot be built, or is not wanted any more: set it to `Rejected`, with the reason and a link to the spike in its Discussions.
    - Otherwise, e.g. when the Outcome only narrows it down: a note in its Discussions.
- **Open questions:** each one under `Raised by`, with the record that holds its answer.
- **New questions** the findings raise, e.g. something nobody asked about: each one goes under Open, with a link to the spike, unless it is technical debt or a feature, which become a TDR or an FTR.
- **Work outside the records,** e.g. tests, code, or `docs/architecture.md` naming a replaced record. It is not written into the spike. Suggest where it goes, e.g. the notes of a work package in `docs/workspace/implementers_notes.md`.

## 4. Write

1. Create each record with `/new-record`, following all its steps. Each new record links to the spike, in its Context if it has one, otherwise in its See Also.
2. Add a note to the Discussions of each record that gets one.
3. In each TDR: write the Solution or the Justification under its heading, taking the heading out of its comment and keeping the hint, and set the state. For a `Planned` TDR, add a link to it to the scope of each confirmed work package, and the work it needs to the package's notes.
4. In each FTR, as planned: write the settled Scenarios, run `/check-scenarios <ID>`, and add the feature to the work packages as in step 5 of `/new-record`; or set it to `Rejected`; or add the note.
5. Move each open question to Answered in `docs/open_questions.md`, with its ID unchanged and links to the spike and the record that holds the answer. Add each new question under Open.
6. Fill the Consequences table of the spike: one row per record from step 1 to 4, and for each its change, and one row per new question, e.g. `New, replaces REQ 0003`, `New question`, `Note in Discussions`, `Solution written`, `Scenarios written`, `Rejected`. If nothing changed, write `None` and the reason.
7. Set the spike's state to `Concluded`.

## 5. Report

Name the created and changed records in one or two lines. Then list the work outside the records from step 3 and where you suggest it goes, and ask before adding it there.
