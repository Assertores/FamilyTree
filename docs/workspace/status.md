# Status
Where the project stands at its last milestone, and where to continue. Overwritten at every milestone; entries link to the records instead of repeating them.

## Milestone
<!-- The tier of the vision that was reached, the date, and for each of its goals and success criteria whether it is met, with what shows it. -->
<!-- TEMPLATE
Tier: Must Have (MVP), YYYY-MM-DD

| Goal or Success Criterion | Met | Evidence |
| ---: | :--- | :--- |
| GOAL | Yes, No, OR Unclear | links to the FTRs, tests or measurements that show it |
-->
Tier: Must Have (MVP), 2026-12-03. Reached, except for one success criterion that can only be measured once the MVP is in the hands of the data collector.

| Goal or Success Criterion | Met | Evidence |
| ---: | :--- | :--- |
| Read the Person Folders and the Relations File | Yes | [FTR 0001](../features/ftr_0001.md) Done; `FamilyTreeTests`, `EndToEndTests` |
| Show every Detail of a Person | Yes | [FTR 0003](../features/ftr_0003.md) Done |
| Show the Pictures and play the Recording | Yes | [FTR 0005](../features/ftr_0005.md) and [FTR 0006](../features/ftr_0006.md) Done, both inside the Browsing Application, as the Should Have tier asks |
| Search for Persons | Yes | [FTR 0002](../features/ftr_0002.md) Done |
| Relations, Parents, Children, Siblings, Partners and the relative Generation | Yes | [FTR 0012](../features/ftr_0012.md) and [FTR 0009](../features/ftr_0009.md) Done; [REQ 0017](../requirements/req_0017.md) to [REQ 0021](../requirements/req_0021.md) |
| Family Tree around a Person, with whole Families | Yes | [FTR 0004](../features/ftr_0004.md) Done |
| Enter a new Person in a form and save it | Yes | [FTR 0007](../features/ftr_0007.md) Done; [FTR 0010](../features/ftr_0010.md) Implemented, see [Where to Continue](#where-to-continue) |
| Run on Windows and Linux | Yes | all tests pass on Linux; the Windows job of continuous integration passed, as confirmed by the user |
| The Applications are in German | Yes | [REQ 0046](../requirements/req_0046.md); the end-to-end tests check the German texts |
| The Library is C99 without external code | Yes | [REQ 0035](../requirements/req_0035.md), [REQ 0036](../requirements/req_0036.md); compiled with `-std=c99 -pedantic-errors`, it includes only standard and operating system headers |
| Builds with only a C99 compiler, without network access | Yes | the compiler-only call of the [implementer's notes](implementers_notes.md#commands), run by hand with gcc and clang on Linux; no test runs it |
| The 18 Persons of the example data set can be reached in the Browsing Application | Yes | checked by hand by the user; no test walks the whole data set |
| The Family Tree shows every Family within the Distance | Yes | [FTR 0004](../features/ftr_0004.md) Done; `BrowsingEndToEndTests` |
| A data collector who is not a programmer enters a complete Person | Unclear | `DataEntryEndToEndTests` save a Person File and read it with the Library; no data collector has used the Data Entry Tool yet |
| A saved Person File can be reopened, changed and saved without losing a field (Should Have) | Yes | [FTR 0008](../features/ftr_0008.md) Done; `DataEntryTests` |
| The test suite passes on Windows and Linux, and the sanitizers report no leaks | Yes | Linux with the sanitizers here; Windows by continuous integration, where the sanitizers are off |
| Every public function of the Library is documented (Should Have) | Yes | the target `documentation` passes |

## Verify
<!-- How to check that the project still works after a pause: the commands, and the result they gave at the milestone, e.g. the number of tests that pass and that are skipped. -->
<!-- TEMPLATE
```
COMMAND
```
Result at the milestone: RESULT
-->
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build
ctest --test-dir build --output-on-failure
```
Result at the milestone: all 9 CTest tests pass on Linux, with the sanitizers on; inside them 558 tests pass, none fails and none is skipped. The counts per executable are in the [implementer's notes](implementers_notes.md#state-of-the-tests).

```
cmake --build build --target documentation
cc -std=c99 -pedantic-errors -Wall -Wextra -Werror -I library/include -c library/src/[!p]*.c library/src/platform_linux.c
```
Result at the milestone: both pass on Linux, the second with gcc and with clang.

## Where to Continue
<!-- The next steps in the order they should be taken, each with the reason for its place and links to its records or work packages, then the unfinished work that has no place in that order yet. -->
<!-- TEMPLATE
1. STEP, because REASON
-->
There are no work packages for the next tier yet.

1. Hand the MVP to the data collector, because only that settles the one Unclear success criterion, and what they report may change the order of everything below.
2. Logs of the Applications ([OQ 0029](../open_questions.md)), because until then every problem report rests on the data collector's own description of it.
3. A sharper definition of a Family, because it is the only Should Have goal that no FTR or REQ carries yet; every other Should Have goal is already Done. It starts from [OQ 0022](../open_questions.md) and [TDR 0010](../issues/tdr_0010.md).
4. Investigate how to handle cycles and other conflicting Relations, in the Resolver and in the Family Tree, instead of refusing the Data Folder ([REQ 0047](../requirements/req_0047.md)), because it touches the same Resolver and layout as step 3. It carries the two Could Have goals about conflicting Relations and Families across Generations, and needs a spike first.
5. Clean up where the test data lies, because it is inconsistent: Data Folders in `tests/data/`, in memory in the Library tests, and written by the tests of the Applications themselves.
6. The technical debt: [TDR 0009](../issues/tdr_0009.md), searching the dates of a Place of Residence; [TDR 0006](../issues/tdr_0006.md), whose test of drag and drop would make [FTR 0010](../features/ftr_0010.md) Done; then [TDR 0001](../issues/tdr_0001.md) to [TDR 0005](../issues/tdr_0005.md), [TDR 0007](../issues/tdr_0007.md) and [TDR 0008](../issues/tdr_0008.md).
7. The other Could Have goals, first a tool to enter Relations, then combining several Data Folders ([OQ 0006](../open_questions.md), [OQ 0007](../open_questions.md)), which is still unsolved.

Without a place in this order yet:
- [SPK 0002](../spikes/spk_0002.md), static analysis with Frama-C, stays Proposed ([OQ 0024](../open_questions.md)).
- [OQ 0032](../open_questions.md), what Save As of the Data Entry Tool is for, and [OQ 0037](../open_questions.md), whether the Family Tree keeps its arrangement when another Person is selected.

## Loose Ends
<!-- Work that was left unfinished and is not visible in the records, e.g. an open branch, uncommitted changes, a deferred test and the open question it waits for, or a leftover outline. -->
<!-- TEMPLATE
- LOOSE END
-->
- The compiler-only call of the Library on Windows is written down, but was never run.
- Two success criteria rest on checks by hand, without a test: the build with only a C99 compiler, and reaching all of the example data set in the Browsing Application.

## Not Written Down Elsewhere
<!-- What the people who worked on the project know and the documents do not say, e.g. a local setup step, an approach that was tried and dropped, or where credentials and test data come from. -->
<!-- TEMPLATE
- NOTE
-->
- Setup: the Applications need Qt 6.12 with Qt Multimedia and the Linguist tools, and `BrowsingEndToEndTests` and `BrowsingWindowTests` need a working sound output, as they play the Recordings for real.
- Sorting Persons by their date of birth, e.g. Siblings, was wanted and dropped: dates are free text that the Library does not interpret ([vision](../vision.md#non-goals)), so there is nothing to sort by.
