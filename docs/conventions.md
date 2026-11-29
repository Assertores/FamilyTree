---
Author: Andreas Edmeier
Created at: 2026-11-15
Last reviewed: 2026-11-15
---
# Family Tree Coding Conventions

## Tooling
<!-- The formatters and linters in use, and where their configuration lives. Rules enforced by these tools are not repeated in this document. -->
| Tool | Purpose | Configuration |
| ---: | :--- | :--- |
| [clang-format](dependencies/dep_0003.md) | formatting of C and C++ | `.clang-format`, taken over from the original implementation |
| [clang-tidy](dependencies/dep_0004.md) | static analysis of the Library, with checks for C and the Power of Ten rules | `library/.clang-tidy` |
| [clang-tidy](dependencies/dep_0004.md) | static analysis of the Applications and tests, with checks for C++ | `.clang-tidy`, taken over from the original implementation |
| [clang](dependencies/dep_0005.md) | the compiler for the Library, the Applications and the tests, on Windows and Linux; the Library is compiled with `-std=c99 -pedantic-errors -Wall -Wextra -Werror` | `library/CMakeLists.txt` |
| [Doxygen](dependencies/dep_0007.md) | HTML documentation of the public header; the target `documentation` fails on any undocumented function or parameter | `cmake/Documentation.cmake` |
| AddressSanitizer, LeakSanitizer | memory errors and leaks while the tests run on Linux | `CMakeLists.txt` |

- clang-tidy runs on the C files too, through `CMAKE_C_CLANG_TIDY`; the original implementation only ran it on C++. CMake passes each language its configuration file explicitly (`cmake/ClangTidy.cmake`), because the tests of the Library are C++ but live below `library/.clang-tidy`.
- Test targets turn off the checks for magic numbers, C arrays and unchecked access (`ft_clang_tidy_for_tests` in `cmake/ClangTidy.cmake`): Person Ids are test data, the tests call the C API with caller buffers, and `CHECK` returns before an unchecked access.
- clang-tidy runs while building; `-DFT_CLANG_TIDY=OFF` turns it off. The build target `format` formats every file in `library/`, `applications/` and `tests/`, and `check-format` and the test `Formatting` fail if one is not formatted.
- `CheckFormat.py` checks the same files without CMake, e.g. from a pre-commit hook with `./CheckFormat.py --files staged --fix`; it formats the files it finds and fails, so they can be added again.
- C++ code that includes the public headers of the Library only gets diagnostics for its own files, through `HeaderFilterRegex`, so the headers need no `NOLINT` blocks.

## Folder Structure
<!-- What goes where in the source and test folders. -->
```
library/
    include/family_tree/    public headers, the only part Applications include
    src/                    implementation of the Library
    tests/                  unit tests of the Library
applications/
    browsing/               Browsing Application
    data_entry/             Data Entry Tool
    translations/           Qt Linguist files shared by the Applications
cmake/                      CMake modules: warnings, clang-tidy, clang-format, Doxygen
tests/
    framework/              the own test framework, check.hpp
    end_to_end/             end-to-end tests from the scenarios of the features
    data/                   Data Folders used as test data
templates/
    person/data.json        a Person File to copy and fill in by hand
    relations.csv           a Relations File to copy and fill in by hand
licenses/                   license texts of the external software that is passed on
spikes/
    spk_<number>/           spike code, never part of the product
```

## Naming
<!-- Naming rules beyond capitalization, e.g. suffixes for certain kinds of classes, verbs for functions, or names for recurring concepts. -->
| Element | Convention | Example |
| ---: | :--- | :--- |
| public function of the Library | `FT_` and CamelCase, starting with a verb | `FT_GetSiblings` |
| public type of the Library | `FT_` and CamelCase | `FT_Context`, `FT_PersonId` |
| public enum constant | `FT_` and upper case | `FT_OK_WITH_WARNINGS` |
| macro | upper case, `FT_` in public headers | `FT_API` |
| internal function | CamelCase, no prefix | `ResolveGenerations` |
| function with internal linkage | `Priv` and CamelCase | `PrivParseResidence` |
| parameter | `a` and CamelCase | `aContext` |
| output parameter | `aOut` and CamelCase | `aOutCount` |
| local variable, struct member | camelBack | `personCount` |
| global constant | `the` and CamelCase | `theCompatibleVersion` |
| C++ member variable | `my` and CamelCase | `myPlayer` |
| words of the domain | the terms of the [glossary](glossary.md) | `Partner`, not `Spouse` |

Texts of the user interface are written in English in the code, as the source texts of the Qt Linguist files; German is their first translation ([REQ 0004](requirements/req_0004.md), [REQ 0046](requirements/req_0046.md)).

## Control Flow
<!-- Rules for loops and branches beyond what the formatter and the linters enforce. -->
- A loop whose step is a single statement that ends every pass, e.g. `++i` or `start = end`, is a `for` loop with that step in its head, so that the step cannot be lost or skipped when the body changes; the variables the step needs are declared in the head, e.g. `for (size_t start = 0, end = 0; start < count; start = end)`, or before the loop if the code after it needs them. A loop whose step differs between branches, or is followed by other statements, stays a `while` loop.
- Early returns are preferred: a function handles the cases it cannot or need not work on first, each with its own `return`, and does its actual work afterwards, without nesting it in an `else`. Within a loop, `continue` does the same: the passes that are skipped are handled first, and the work of the loop follows unindented.
- A function with side effects is not called within a condition joined by `&&` or `||`, nor in such a `return`, because whether it runs then depends on the conditions before it, and the condition hides where the actual work happens and that the state after it has changed. It is called in a statement of its own, e.g. `const bool goesOn = PrivStep(aReader, token);`, and its result is checked afterwards. A single checked call, e.g. `if (!PrivReadHex(aText, &value))`, is fine.
- A loop that makes its progress in the body, e.g. a parser that reads tokens until a closing bracket, gets a counter as its fixed upper bound ([ADR 0011](decisions/adr_0011.md), Rule 2), named `pass`, and leaves from within its body; a comment says why the bound holds, e.g. that each pass consumes at least one character. A loop that walks a structure without a countable bound, e.g. a list, says in a comment why it ends.

## Error Handling
<!-- How errors are signaled, where they are caught, and what is reported to the user. -->
- Every public function of the Library returns `FT_Result`, and returns its results through output parameters, see [ADR 0008](decisions/adr_0008.md).
- Every public function checks its parameters; internal functions state their preconditions with `assert`, see [ADR 0011](decisions/adr_0011.md).
- Every return value is checked.
- A `switch` over an enum lists every value of the enum and has no `default` case, so that the compiler warns (`-Wswitch`) when a value is added to the enum later; a `default` case would silently take the new value. A value outside the enum, e.g. one an Application passed, is handled after the `switch`, which also keeps compilers that cannot see that every case returns from warning about a missing return value.
- A problem in the data is a warning: the Library works around it, reports it to the Trace, and returns `FT_OK_WITH_WARNINGS`. A call that cannot do what was asked returns an error.
- Every function judges its own task: a function that cannot do what it was asked returns a failure, also when its caller works around it, e.g. a Person File that cannot be read is a failure of the parser and a warning of the creation. Internal functions return the internal `Result` for that, which never leaves the Library, see [ADR 0022](decisions/adr_0022.md).
- The Applications show warnings and errors to the user in German, in words a data collector understands, and name the file concerned.

## Logging
<!-- What gets logged, and at which level. -->
The Library writes its reports as lines into the Trace buffer of the Application, see [ADR 0018](decisions/adr_0018.md). Only the Trace writer touches the Trace; every other function passes it on, also when it is a null pointer. Every public function, and every internal function that does a task worth skipping when it worked, e.g. reading one Person File, opens a Subtrace and closes it with its result. Decisions the code takes, e.g. which branch of a condition, are reported as steps. A Subtrace that succeeds keeps only a summary of its steps; one with warnings keeps its warnings, and one that fails keeps every line, so steps are what explains a failure, and warnings must make sense on their own.

| Level | Used for |
| ---: | :--- |
| STEP | what the Library does, to follow its flow, e.g. reading a Person File or resolving the Generations |
| WARNING | a problem in the data that the Library worked around, e.g. a skipped Person File, an unknown key, an unknown Relation Type, or a missing Media file |
| ERROR | a failure that keeps a call from doing what was asked, e.g. conflicting Generations or an unknown Person Id |

Every warning names the file it is about, e.g. the Person Folder `3_Clara` or `relations.csv`, and, where one applies, the key, the Person Id or the Relation Type concerned. The error of conflicting Generations names the Person Ids of the Relations involved.

## Comments
<!-- The comment style, e.g. Doxygen, and what must be documented. -->
- Every public function and type of the Library is documented in its header file in Doxygen format with `///`, in English, as the original implementation did.
- The documentation of a function says whether it returns a view into the Context or fills a caller buffer, and how large the buffer has to be.
- Comments in the code explain why, not what.
- Code that relies on something the types and checks cannot guarantee is visible as such at a glance: it gets a function of its own, named after what it does, e.g. `PrivWritableTexts`, with a comment why it is safe. This holds for removing `const`, reading memory as another type, turning a pointer into a number or into an index of an array it was not taken from in the same function, and conversions that can lose or change a value, e.g. from `size_t` to `int`. It does not hold for giving memory from an allocator its type, for reading the bytes of a text as `unsigned char`, or for the difference of two pointers into the same array within one function. Such code is never hidden in a detour that gets the same result without a cast, e.g. looking up the index of an element again to get a pointer without `const`. A function that writes to an object takes it without `const`, also when it reaches the object through another one.
- A check of the compiler or of clang-tidy is turned off only for the lines that need it, with the reason next to it.

## Tests
<!-- How test files and test functions are named, where test data lives, and how tests reference the scenarios they cover. -->
- Tests are written in C++ with the project's own test framework `tests/framework/check.hpp`, see [ADR 0036](decisions/adr_0036.md). Qt Test is only used for the parts of the graphical Applications that need simulated input.
- Unit tests of the Library live in `library/tests/`, one file per component or topic, e.g. `media_tests.cpp`. They call the public API only, and read their data from an in-memory Data Folder that answers the Questions (`library/tests/support/test_support.hpp`, the CMake target `FamilyTree::TestSupport`), so they stay valid however the Library is built inside. Every module has a suite function `bool <Module>Suite()` that runs its tests with `RUN(...)`; every test is a function `bool <Behavior>()` named after the behavior it checks, e.g. `MatchesAnyOfSeveralFirstNames`.
- Every test references the requirement it checks by the path of the record, e.g. `docs/requirements/req_0016.md`, in a comment above the test.
- End-to-end tests live in `tests/end_to_end/`, call the public API on the Data Folders of `tests/data/` on disk, see [ADR 0035](decisions/adr_0035.md), and reference the scenario they cover by path and anchor, e.g. `docs/features/ftr_0004.md#the-closest-family`.
- End-to-end tests of an Application live in the folder `tests/end_to_end/` of the Application, as `tests/end_to_end/` is built without Qt too. They operate its window with simulated input and the real message boxes; only the dialogs of the operating system answer by themselves. A small Data Folder that only one of their scenarios needs may be written by the test itself, next to its steps.
- Test data lives in `tests/data/`, one Data Folder per situation, named after what it contains, e.g. `conflicting_generations/`.
- The tests of the Library run with AddressSanitizer and LeakSanitizer on Linux, and fail on any leak.
