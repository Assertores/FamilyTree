---
Author: Andreas Edmeier
Created at: 2026-11-15
Last reviewed: 2026-11-15
---
# Family Tree Architecture

## Context
<!-- The system as a single box: the people who use it and the external systems it interacts with. -->
```mermaid
flowchart TB
    member(["Family member<br>explores the family"])
    collector(["Data collector<br>records the family"])
    integrator(["Integrator<br>builds own Applications"])
    system["Family Tree<br>Library and Applications"]
    data["Data Folder<br>plain text files and Media"]:::external
    os["Operating system<br>file system, image viewer, audio player"]:::external
    member -->|searches, explores, listens| system
    collector -->|enters and corrects Persons| system
    integrator -->|calls the C API| system
    system -->|reads and writes| data
    system -->|lists folders, reads files, opens Media| os
    classDef external fill:#999,color:#fff
```

| Name | Type | Description |
| ---: | :--- | :--- |
| Family member | Person | explores the family with the Browsing Application: searches, looks at Details, Pictures and the Family Tree, listens to Recordings |
| Data collector | Person | records the family with the Data Entry Tool; may only speak German |
| Integrator | Person | builds an own Application on the Library |
| Future maintainer | Person | revives the project after a long time; reads the records and builds the Library with nothing but a C99 compiler |
| Family Tree | System | the Library and the Applications of this project |
| Data Folder | External System | the family's data as plain text files and Media, see [ADR 0001](decisions/adr_0001.md) |
| Operating system | External System | lists folders, reads files, and opens Media with its default programs |

## Containers
<!-- The separately runnable or deployable parts of the system (applications, services, databases, ...), their technology, and how they communicate. -->
```mermaid
flowchart TB
    member(["Family member"])
    collector(["Data collector"])
    subgraph system [Family Tree]
        browsing["Browsing Application<br>C++, Qt"]
        entry["Data Entry Tool<br>C++, Qt"]
        lib["Library<br>C99"]
    end
    data[("Data Folder<br>JSON, CSV, Media")]:::external
    member -->|explores| browsing
    collector -->|enters Persons| entry
    browsing -->|C API| lib
    lib -->|reads through Questions| data
    entry -->|reads and writes Person Files| data
    collector -->|writes relations.csv by hand| data
    browsing -->|opens Media| data
    classDef external fill:#999,color:#fff
```

| Name | Technology | Description |
| ---: | :--- | :--- |
| Library | C99, no dependencies | reads a Data Set into an immutable Context and answers every question about it, see [ADR 0002](decisions/adr_0002.md) and [ADR 0003](decisions/adr_0003.md) |
| Browsing Application | C++, Qt | search, Details, Family Tree, picture carousel and story player for family members, see [ADR 0010](decisions/adr_0010.md) |
| Data Entry Tool | C++, Qt | form to enter and correct Person Files, in German; works on the Person Files directly, without the Library |
| Data Folder | JSON, CSV, image and audio files | the family's data, see [ADR 0001](decisions/adr_0001.md) |

## Components
<!-- The main building blocks of the system, their responsibilities, and how they connect to each other, to the users and to external systems. With containers: one subsection per container. -->
### Library
```mermaid
flowchart TB
    app(["Application"])
    subgraph lib [Library]
        api["Public API<br>FT_ functions, FT_Result"]
        builder["Builder<br>Questions and answers"]
        parsers["Parsers<br>JSON, CSV"]
        resolver["Resolver<br>Generations, Families, Siblings, Partners"]
        context["Context<br>immutable after creation"]
        queries["Queries<br>views and caller buffers"]
        defaults["Default Platform<br>Windows, Linux"]
        trace["Trace writer<br>text buffer"]
    end
    os["Operating system"]:::external
    app -->|calls| api
    api --> builder
    api --> queries
    builder -->|asks| app
    builder -->|default answers| defaults
    builder -->|text| parsers
    parsers -->|structs| builder
    builder -->|structs| context
    context -->|sorted Persons and Relations| resolver
    resolver -->|Generations, Families, Siblings, Partners| context
    queries -->|read| context
    defaults --> os
    api --> trace
    classDef external fill:#999,color:#fff
```

| Name | Technology | Description |
| ---: | :--- | :--- |
| Public API | C99 headers in `include/family_tree/` | every function returns `FT_Result` and takes an optional `FT_Trace`, see [ADR 0008](decisions/adr_0008.md) |
| Builder | module | asks the Questions needed to read a Data Set, checks every answer, has the text parsed, and hands the parsed structs to the creation of the Context, see [ADR 0005](decisions/adr_0005.md) |
| Parsers | module | parse the text of Person Files and Relations Files and return their content as structs, without knowing about Contexts or other files; written by hand without external code, see [ADR 0019](decisions/adr_0019.md), and for JSON [ADR 0021](decisions/adr_0021.md) |
| Resolver | module | computes Parents, Children, Siblings, Partners, Families and Generations iteratively from the sorted Persons and their Relations, and detects conflicting Generations; called by the creation of the Context, see [ADR 0027](decisions/adr_0027.md) |
| Context | data structure | holds the Data Set and everything derived from it; its creation sorts the Persons, removes duplicate Person Ids, collects the Relations of each Person, has the Resolver compute the rest, and builds the Context from all of it; read only after creation, see [ADR 0003](decisions/adr_0003.md); kept in an arena, see [ADR 0019](decisions/adr_0019.md) |
| Queries | module | return views into the Context, or fill caller buffers, see [ADR 0025](decisions/adr_0025.md); includes the search, see [ADR 0031](decisions/adr_0031.md), and the Family Tree query, see [ADR 0024](decisions/adr_0024.md) and its walk in [ADR 0032](decisions/adr_0032.md) |
| Default Platform | module | answers Questions on Windows and Linux, and opens Media with the default programs, see [ADR 0006](decisions/adr_0006.md); one source file per operating system, see [ADR 0033](decisions/adr_0033.md) |
| Trace writer | module | appends lines to the Application's text buffer, compacts every Subtrace that closes without an error, and drops the oldest lines when the buffer is full, see [ADR 0018](decisions/adr_0018.md) |

### Browsing Application
```mermaid
flowchart TB
    member(["Family member"])
    subgraph browsing [Browsing Application]
        window["Main window and its parts<br>Qt Widgets"]
        tree["Family Tree view<br>QGraphicsScene, QGraphicsView"]
        player["Story player<br>QMediaPlayer"]
        media["Media part<br>QImageReader, QDesktopServices"]
        mediator["Mediator and History<br>C++"]
        commands["Commands<br>C++"]
        questions["User questions<br>QFileDialog, QMessageBox"]
        adapter["Context adapter<br>C++"]
        translations["Translations<br>Qt Linguist files"]
    end
    lib["Library"]
    data[("Data Folder")]:::external
    member -->|searches, selects a Person, reads| window
    member -->|explores| tree
    member -->|listens| player
    member -->|looks at Pictures, starts a Recording| media
    member -->|chooses the Data Folder, answers| questions
    window -->|commands| mediator
    tree -->|commands| mediator
    media -->|commands| mediator
    player -->|commands| mediator
    mediator -->|runs| commands
    mediator -->|shows the selected Person and the notice| window
    commands -->|answer the search| window
    commands -->|read| adapter
    commands -->|ask| questions
    commands -->|select, replace| mediator
    commands -->|Recording to play| player
    adapter -->|Questions and answers, queries| lib
    window -->|shows| tree
    window -->|Pictures of the selected Person| media
    player -->|reads the Recording| data
    media -->|reads the Pictures| data
    translations -.->|German text| browsing
    classDef external fill:#999,color:#fff
```

| Name | Technology | Description |
| ---: | :--- | :--- |
| Main window and its parts | Qt Widgets | the search, the Relations, the Details, the navigation and the notice; turns what the user does into commands, see [ADR 0043](decisions/adr_0043.md) |
| Family Tree view | QGraphicsScene, QGraphicsView | draws the Family Tree, see [ADR 0044](decisions/adr_0044.md); orders the Generations, see [ADR 0045](decisions/adr_0045.md), and spaces them, see [ADR 0046](decisions/adr_0046.md); asks for its layout with commands and gets it computed in the background, see [ADR 0047](decisions/adr_0047.md) |
| Story player | QMediaPlayer | the bar that plays, pauses and continues a Recording, also while another Person is selected, see [ADR 0048](decisions/adr_0048.md) |
| Media part | QImageReader, QDesktopServices | shows the Pictures of the selected Person one at a time, opens them with the operating system, and starts their Recording, see [ADR 0048](decisions/adr_0048.md) |
| Mediator and History | C++ | owns the Context adapter and the main window, runs every command, and holds which Person is selected and which were before, see [ADR 0043](decisions/adr_0043.md) |
| Commands | C++ | one command per action of the user, see [ADR 0043](decisions/adr_0043.md) |
| User questions | QFileDialog, QMessageBox | the dialog that chooses the Data Folder, the message boxes and the window Warnings, replaced by a fake in the tests, see [ADR 0043](decisions/adr_0043.md) |
| Context adapter | C++ | the only part that calls the Library: creates the Context through the Questions, and turns its C types into C++ types, see [ADR 0043](decisions/adr_0043.md) |
| Translations | Qt Linguist files | all text of the user interface, German first, embedded in the executable, see [ADR 0039](decisions/adr_0039.md) |

### Data Entry Tool
```mermaid
flowchart TB
    collector(["Data collector"])
    subgraph entry [Data Entry Tool]
        form["Form<br>Qt Widgets"]
        mediator["Mediator<br>C++"]
        commands["Commands and their factories<br>C++"]
        questions["User questions<br>QFileDialog, QMessageBox"]
        file["Person File reader and writer<br>QJsonDocument"]
        translations["Translations<br>Qt Linguist files"]
    end
    data[("Data Folder")]:::external
    collector -->|fills in, corrects| form
    collector -->|chooses files, answers| questions
    form -->|commands from its factories| mediator
    mediator -->|runs on the current document| commands
    mediator -->|fills again after New and Open| form
    commands -->|changes, entry by entry| file
    commands -->|asks| questions
    commands -->|opens, writes, ends the application| mediator
    file -->|reads and writes Person Files| data
    translations -.->|German text| entry
    classDef external fill:#999,color:#fff
```

| Name | Technology | Description |
| ---: | :--- | :--- |
| Form | Qt Widgets | every Detail, the Person Id and the Media references of a Person; turns each action of the user into a command, see [ADR 0038](decisions/adr_0038.md) |
| Mediator | C++ | owns the Person File document and the windows, runs every command, and is the only part that replaces the document, see [ADR 0038](decisions/adr_0038.md) |
| Commands and their factories | C++ | one command per action of the user and field; the file commands run New, Open, Save, Save As, closing and About, and check the Person Id and the Media, see [ADR 0038](decisions/adr_0038.md) |
| User questions | QFileDialog, QMessageBox | the file dialogs of the operating system and the message boxes, replaced by a fake in the tests, see [ADR 0038](decisions/adr_0038.md) |
| Person File reader and writer | QJsonDocument | the class `PersonFileDocument`: reads a Person File, and writes it in the current Format Version; keeps the keys it does not know, which the structs of the Library would drop, and changes only the entry a command names, see [ADR 0037](decisions/adr_0037.md). Its interface uses standard C++ types only, so it is tested without the form |
| Translations | Qt Linguist files | all text of the user interface, German first, embedded in the executable, see [ADR 0039](decisions/adr_0039.md) |

## Interfaces
<!-- The most important high-level interfaces between containers or components, or to external systems. -->
| Interface | Provider | Consumers | Protocol | Description |
| ---: | :--- | :--- | :--- | :--- |
| Public API | Library | Applications | C function calls | creating, querying and freeing a Context; see the overview below, and [ADR 0020](decisions/adr_0020.md) for the signatures |
| Questions | Library | Applications | C function calls, `FT_StartCreate` and `FT_Continue` | the Library asks for folders, files and parsed content while it creates a Context, see [ADR 0005](decisions/adr_0005.md) |
| Trace | Library | Applications | text buffer | lines of level, function and message, see [ADR 0018](decisions/adr_0018.md) |
| Person File | Data Entry Tool, data collector | Library | JSON file, UTF-8 | see [REQ 0002](requirements/req_0002.md) and [REQ 0003](requirements/req_0003.md) |
| Relations File | data collector | Library | CSV file, UTF-8 | see [REQ 0006](requirements/req_0006.md) and [REQ 0007](requirements/req_0007.md) |

### Public API of the Library
The functions of the Library, by group. The full signatures are in the public header [api.h](../library/include/family_tree/api.h), see [ADR 0020](decisions/adr_0020.md).

| Group | Function | Purpose |
| ---: | :--- | :--- |
| Creation | `FT_Create` | creates a Context from a Data Folder in one call, with the Default Platform |
| Creation | `FT_StartCreate`, `FT_Continue` | create a Context through Questions the Application answers |
| Creation | `FT_CancelCreate` | stops a creation that is not over |
| Creation | `FT_Free` | frees a Context and everything it returned |
| Upper bound | `FT_GetPersonCount` | the size every caller buffer can be allocated with, see [ADR 0026](decisions/adr_0026.md) |
| Views | `FT_GetPerson` | all Details of a Person |
| Views | `FT_GetRelations` | the Relations of a Person |
| Views | `FT_GetParents`, `FT_GetChildren`, `FT_GetSiblings`, `FT_GetPartners` | the closest relatives of a Person |
| Views | `FT_GetFamilies` | pointers to the Families of a Person, each with its Parents and Children, see [ADR 0023](decisions/adr_0023.md) |
| Views | `FT_GetPicturePaths`, `FT_GetRecordingPath` | the paths of the Media of a Person |
| Values | `FT_GetRelativeGeneration` | the Generation of a Person relative to another |
| Values | `FT_IsDefaultString` | whether a Detail is the default string, i.e. missing in the Person File |
| Buffer queries | `FT_Search` | the Persons matching a search; without search texts and with a minimum of 0, every Person |
| Buffer queries | `FT_GetCommonParents`, `FT_GetCommonChildren` | the Parents or Children a set of Persons have in common |
| Buffer queries | `FT_GetFamilyTree` | the Families of the Family Tree around a Person, see [ADR 0024](decisions/adr_0024.md) |
| Media defaults | `FT_DefaultShowPicture`, `FT_DefaultPlayRecording` | open a Picture or a Recording with the program of the operating system |
| Media defaults | `FT_ShowPicturesOfPerson`, `FT_PlayRecordingOfPerson` | look up the Media of a Person and open them the default way, in one call |

## See Also
 - [ADR 0020](decisions/adr_0020.md) the full Public API of the Library
 - [ADR 0002](decisions/adr_0002.md) why the Library is C99 and the Applications are free
 - [ADR 0011](decisions/adr_0011.md) the rules the Library's code follows
