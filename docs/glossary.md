# Glossary
Terms with a specific meaning in this project, in alphabetical order. Link to a term from other documents with `[Term](glossary.md#term)`.

## Terms
<!-- TEMPLATE
### TERM
DEFINITION
-->
### Application
A program built on top of the [Library](#library), e.g. the [Browsing Application](#browsing-application) or the [Data Entry Tool](#data-entry-tool).

### Browsing Application
The [Application](#application) with which family members explore a [Data Set](#data-set): they search for [Persons](#person), see their [Details](#detail), look at the [Family Tree](#family-tree) around them, look at their [Pictures](#picture) and listen to their [Recording](#recording).

### Builder
The part of the [Library](#library) that creates a [Context](#context): it asks the [Questions](#question), has the answers parsed, and hands the parsed data on to be resolved.

### Caller Buffer
Memory an [Application](#application) provides for a result of the [Library](#library) that depends on parameters, e.g. a search; its largest needed size is known before the call.

### Card
A box in a window of the [Browsing Application](#browsing-application) that stands for a [Person](#person) and shows a few of their [Details](#detail).

### Child
[Person](#person) B is a Child of Person A if a [Relation](#relation) from A to B has the [Relation Type](#relation-type) Strictly Lower, or a Relation from B to A has the Relation Type Strictly Higher.

### Context
One independent instance of the [Library](#library) that holds one [Data Set](#data-set). Everything the Library stores belongs to a Context.

### Data Collector
The family member who gathers and records the data of the family, usually with the [Data Entry Tool](#data-entry-tool); not a programmer, and may only speak German.

### Data Entry Tool
The [Application](#application) with which a data collector fills in the [Details](#detail) of a [Person](#person) in a form and saves them as a [Person File](#person-file).

### Data File
A [Person File](#person-file) or a [Relations File](#relations-file).

### Data Folder
A folder that contains one [Person Folder](#person-folder) for every [Person](#person), and a [Relations File](#relations-file).

### Data Set
All [Persons](#person) and [Relations](#relation) read into one [Context](#context), from one or more [Data Folders](#data-folder).

### Default Platform
The [Platform](#platform) the [Library](#library) brings along for Windows and Linux. It is used for every part of the Platform that an [Application](#application) does not replace, i.e. for every [Question](#question) the Application leaves to the default.

### Default String
The empty text a [Context](#context) returns for every missing [Detail](#detail). It is recognized by its address, not by its content.

### Detail
One piece of information about a [Person](#person) from a [Person File](#person-file): title, first names, title of nobility, last names, gender, date of birth, place of birth, date of death, place of death, professions, [Places of Residence](#place-of-residence), or remarks.

### Distance
The smallest number of steps from a [Person](#person) to a [Family](#family), where a step goes from one Family to another through a Person who is a member of both. The Families the Person is a member of have the Distance 0.

### Error
A failure that kept a call of the [Library](#library) from doing what was asked, e.g. conflicting [Generations](#generation) or an unknown [Person Id](#person-id).

### Family
All [Parents](#parent) of a [Child](#child) together with all the Children these Parents have in common. The Parents and the Children are the members of the Family. A [Person](#person) is a member of every Family they are a Parent or a Child in, so a Child whose Parents are not all Parents of the same other Children can be a Child in several Families.

In terms of graph theory, take the directed graph in which every Person is a vertex and every Parent has an edge to each of their Children. A Family is a maximal biclique of this graph, i.e. a maximal complete bipartite subgraph, with the Parents as one part and the Children as the other, whose Parents are exactly all Parents of at least one of its Children. Written as sets: for the set P of all Parents of a Child, the Family is P together with the set of all Persons who are a Child of every Person in P. Not every maximal biclique is a Family: if a Person has one Child with a Partner and another Child with another Partner, the Person alone with both Children is a maximal biclique, but no Child has that Person as its only Parent.

### Family Connector
The vertical line of a [Family](#family) in the drawing of a [Family Tree](#family-tree) that passes a [Generation](#generation) on the way to a [Child](#child) further down, as a [Generation Entry](#generation-entry) of its own.

### Family Graph
All [Persons](#person) that are connected to each other by a chain of [Parents](#parent) and [Children](#child). A [Data Set](#data-set) can consist of several Family Graphs that are not connected to each other.

### Family Line
The horizontal line of a [Family](#family) in a [Plumbing Section](#plumbing-section) of the drawing of a [Family Tree](#family-tree), from the leftmost to the rightmost [Generation Entry](#generation-entry) it joins above and below.

### Family Member
Anyone in the family who explores its history, today or generations from now, usually with the [Browsing Application](#browsing-application).

### Family Tree
The selected [Person](#person), and all [Families](#family) within a given [Distance](#distance) of them together with all their members, ordered by [Generation](#generation). The Family Tree always contains the selected Person, also if they are a member of no Family.

### Field
An element of a window of an [Application](#application) in which the user enters, chooses or changes a value, e.g. a text field, a check box or a list of tags.

### Format Version
A UUID in every data file that states which version of the file format the file is written in. Every version of the format has a UUID of its own, so that versions can develop separately from each other without conflicting version numbers. The [Person File](#person-file) and the [Relations File](#relations-file) are different formats, each with UUIDs of its own.

### Generation
The level of a [Person](#person) in their [Family Graph](#family-graph), counted from 0 at the highest level downwards, i.e. towards the [Children](#child). A higher Generation has a smaller number, a lower Generation a larger one.

### Generation Entry
What a [Generation](#generation) holds in the drawing of a [Family Tree](#family-tree): the box of a [Person](#person), or a [Family Connector](#family-connector).

### Integrator
A programmer who builds an own [Application](#application) on the [Library](#library).

### Library
The C library at the core of the project, which reads [Data Sets](#data-set) and answers questions about them.

### Media
The [Pictures](#picture) and the [Recording](#recording) of a [Person](#person).

### Parent
[Person](#person) A is a Parent of Person B if B is a [Child](#child) of A.

### Partner
Two [Persons](#person) are Partners if they have at least one [Child](#child) in common. A [Relation](#relation) with the [Relation Type](#relation-type) Unrestricted alone does not make two Persons Partners.

### Person
A member of the family, described by a [Person File](#person-file) and connected to others by [Relations](#relation).

### Person File
A JSON file that holds the [Person Id](#person-id), the [Format Version](#format-version), the [Details](#detail) and the references to the [Media](#media) of one [Person](#person).

### Person Folder
A folder inside a [Data Folder](#data-folder) that holds the [Person File](#person-file) and the [Media](#media) of one [Person](#person).

### Person Id
An integer that identifies a [Person](#person) within a [Data Folder](#data-folder). The [Person File](#person-file) and the [Relations File](#relations-file) refer to a Person by it.

### Picture
An image file of a [Person](#person), referenced by the [Person File](#person-file).

### Place of Residence
A place where a [Person](#person) lived, with an optional start date and end date.

### Platform
The replaceable part through which the [Library](#library) accesses the operating system: listing folders, checking whether files exist, and reading files. The Library reaches it by asking [Questions](#question).

### Plumbing Section
The space between two [Generations](#generation) in the drawing of a [Family Tree](#family-tree), which holds the [Family Lines](#family-line) that join them.

### Question
A request the [Library](#library) makes to the [Application](#application) while it creates a [Context](#context), e.g. for the folders in a path or the content of a file. The Application answers it itself, or leaves the answer to the [Default Platform](#default-platform).

### Recording
An audio file of a [Person](#person), referenced by the [Person File](#person-file), e.g. the Person telling a story about their life.

### Relation
An entry in the [Relations File](#relations-file) that connects two [Persons](#person), with a [Relation Type](#relation-type), and optionally a [Relationship](#relationship), a start date and an end date. A Relation goes from the first Person to the second.

### Relation Type
The kind of a [Relation](#relation) with regard to [Generations](#generation): Unrestricted if it does not restrict the Generations, e.g. a marriage; Strictly Lower if the second [Person](#person) is in a lower Generation than the first, e.g. a child; Strictly Higher if the second Person is in a higher Generation than the first, e.g. a parent.

### Relations File
A CSV file in a [Data Folder](#data-folder) that lists the [Relations](#relation) between the [Persons](#person) of that Data Folder.

### Relationship
A free text that describes a [Relation](#relation) by what the second [Person](#person) is to the first, e.g. "stepfather" if the second Person is the stepfather of the first.

### Runtime Dependency
External software that an [Application](#application) needs while it runs, and is passed on with, e.g. Qt. Each one has a record with the scope Runtime in the [dependencies](dependencies/README.md); software that is only needed to develop the project is none.

### Sibling
Two [Persons](#person) are Siblings if they have at least one [Parent](#parent) in common.

### Step
Something the [Library](#library) did, reported to the [Trace](#trace) to follow its flow, e.g. reading a [Person File](#person-file).

### Story Player
The part of the [Browsing Application](#browsing-application) that plays a [Recording](#recording), a bar below all other parts of its window, called the player for short. It belongs to the Recording started last, not to the selected [Person](#person).

### Subtrace
A part of the [Trace](#trace) that covers one task of the [Library](#library), e.g. reading a [Person File](#person-file), and shows its outcome, so that a successful task can be skipped without reading it.

### Trace
A record of the steps the [Library](#library) takes and the failures it runs into, handed to the Library by an [Application](#application). If the Application hands none over, the Library uses a Trace that discards every report.

### View
A read only pointer into a [Context](#context), returned by the [Library](#library) instead of a copy; valid until the Context is freed.

### Warning
A problem in the data that the [Library](#library) worked around, while the call still did what was asked, e.g. a skipped [Person File](#person-file) or an unknown key.
