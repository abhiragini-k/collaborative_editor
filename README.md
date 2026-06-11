# Two-User Collaborative Text Editor

A C++17 console-based simulation of two users editing the same text document.
The application supports text insertion, deletion, replacement, undo, redo,
basic conflict detection, activity logging, and file persistence.

The project extends a conventional undo/redo editor by introducing two named
users with independent histories while maintaining one shared document. Every
successful operation updates the real `shared_document.txt` file, allowing the
editing process to be observed live.

## Project Motivation

A basic text editor normally contains:

- One text buffer
- One undo stack
- One redo stack

This project adds a collaboration layer:

- User A and User B edit the same document.
- Each user has an independent command history.
- A global history preserves the actual order of shared edits.
- Overlapping edits made by different users are marked as conflicts.
- A deterministic last-write-wins policy resolves conflicts.
- Every operation is recorded in a linked-list activity log.
- The physical text file is updated after every operation.

The result remains understandable enough to study line by line while covering
multiple C++ and data-structure concepts in one connected application.

## What Makes It Different

Most undo/redo simulations demonstrate only stack operations for one user.
This project introduces the additional problems created by shared editing:

1. Maintaining separate histories for two users
2. Preserving the global order of edits
3. Preventing an older command from being undone before a newer shared edit
4. Detecting overlapping text ranges
5. Applying a clear conflict-resolution policy
6. Synchronizing the in-memory buffer with a real text file

It is an educational collaborative-editor model. It does not claim to reproduce
the internal algorithms used by production systems such as Google Docs.

## Features

- Shared text document stored in `shared_document.txt`
- User A and User B
- Insert, delete, and replace operations
- Independent undo and redo histories
- Global command-order tracking
- Range-based conflict detection
- Last-write-wins conflict resolution
- Linked-list activity log
- Session summary save and load
- Custom exception handling
- Interactive menu
- Automatic simulation
- Automated self-tests

## Course Concepts Demonstrated

| Concept | Implementation |
|---|---|
| Classes and objects | `TextBuffer`, command classes, histories, and `CollaborativeEditor` |
| Encapsulation | Document text and stack data are accessed through class methods |
| Abstraction | `Command` defines a common editing interface |
| Inheritance | Insert, delete, and replace commands derive from `Command` |
| Runtime polymorphism | Derived commands are executed through `shared_ptr<Command>` |
| Templates | `SimpleStack<T>` and `CommandHistory<T>` are generic |
| Stack | Undo, redo, and global command order use LIFO behavior |
| Linked list | `std::list<string>` stores the activity log |
| STL containers | `std::vector` and `std::list` |
| Iterators | The activity log is traversed using a list iterator |
| Smart pointers | `shared_ptr<Command>` manages polymorphic command objects |
| File I/O | `ifstream` and `ofstream` load and save data |
| Exception handling | `EditorError`, `throw`, and `try/catch` |
| Strings | `std::string` insert, erase, replace, and substring operations |
| Algorithms | Range-overlap conflict detection and last-write-wins policy |

## Syllabus Mapping

| Experiment | Coverage in this project |
|---|---|
| Experiment 2: OOP | Abstraction, encapsulation, inheritance, and polymorphism |
| Experiment 3: Exception Handling and File I/O | Document persistence, session files, validation, and error handling |
| Experiment 4: Data Structures | Undo/redo stacks and linked-list activity log |
| Experiment 8: Containers and Iterators | `vector`, `list`, and iterator-based display |
| Experiment 9: Templates | Generic stack and history classes |
| Experiment 10: Templatized Data Structures | Reusable stacks storing commands and edit records |

## System Architecture

```mermaid
classDiagram
    class CollaborativeEditor {
        -TextBuffer buffer
        -CommandHistory historyA
        -CommandHistory historyB
        -SimpleStack globalUndo
        -SimpleStack globalRedo
        -list activityLog
        +insert()
        +remove()
        +replace()
        +undo()
        +redo()
        +saveSession()
        +loadSession()
    }

    class TextBuffer {
        -string text
        +insert()
        +remove()
        +replace()
        +setText()
        +getText()
    }

    class Command {
        <<abstract>>
        #int position
        #int timeStamp
        +execute()
        +undo()
        +getDescription()
        +affectedLength()
    }

    class InsertCommand
    class DeleteCommand
    class ReplaceCommand
    class CommandHistory
    class SimpleStack

    Command <|-- InsertCommand
    Command <|-- DeleteCommand
    Command <|-- ReplaceCommand
    CollaborativeEditor *-- TextBuffer
    CollaborativeEditor *-- CommandHistory
    CommandHistory *-- SimpleStack
    CollaborativeEditor --> Command
```

## Project Workflow

```mermaid
flowchart TD
    Start["Start application"] --> Init["Create shared_document.txt<br/>and initialize both histories"]
    Init --> Menu["Display menu"]
    Menu --> Choice{"Selected operation"}

    Choice -->|Insert / Delete / Replace| Input["Read user, position,<br/>length, and text"]
    Input --> Validate{"Input range valid?"}
    Validate -->|No| Error["Throw and catch EditorError"]
    Error --> Menu

    Validate -->|Yes| Create["Create derived Command object"]
    Create --> Conflict{"Overlaps the latest edit<br/>from the other user?"}
    Conflict -->|Yes| Mark["Mark conflict:<br/>last write wins"]
    Conflict -->|No| Execute["Execute command"]
    Mark --> Execute

    Execute --> Histories["Push command to user history<br/>and global history"]
    Histories --> Log["Append activity log"]
    Log --> File["Rewrite shared_document.txt"]
    File --> Menu

    Choice -->|Undo| UndoCheck{"Did this user make<br/>the latest shared edit?"}
    UndoCheck -->|No| Error
    UndoCheck -->|Yes| Undo["Undo command and<br/>move it to redo"]
    Undo --> File

    Choice -->|Redo| Redo["Execute command again<br/>and move it to undo"]
    Redo --> File

    Choice -->|Save / Load| Persistence["Perform file operation"]
    Persistence --> Menu
    Choice -->|Exit| End["End application"]
```

## Edit Data Flow

```mermaid
sequenceDiagram
    actor User
    participant Editor as CollaborativeEditor
    participant Command
    participant Buffer as TextBuffer
    participant History as CommandHistory
    participant File as shared_document.txt

    User->>Editor: Select operation and provide input
    Editor->>Editor: Validate user and text range
    Editor->>Command: Create Insert/Delete/Replace command
    Editor->>Editor: Check overlap with latest edit
    Editor->>Command: execute(buffer)
    Command->>Buffer: Modify shared string
    Editor->>History: Push command
    Editor->>File: Write updated document
    Editor-->>User: Display document and stack state
```

## Technical Design

### Text buffer

`TextBuffer` owns the shared `std::string`. It validates positions before
calling the standard string operations:

- `insert(position, text)`
- `erase(position, count)`
- `replace(position, count, text)`
- `substr(position, count)`

Invalid positions or ranges throw an `EditorError`.

### Command pattern

`Command` is an abstract base class. Every editing operation implements:

```cpp
virtual void execute(TextBuffer& buffer) = 0;
virtual void undo(TextBuffer& buffer) = 0;
```

The derived commands store the information required to reverse themselves:

- `InsertCommand` remembers the inserted text.
- `DeleteCommand` saves the deleted text.
- `ReplaceCommand` saves the original and replacement text.

### Generic command history

`SimpleStack<T>` is a templated stack implemented using `std::vector<T>`.
`CommandHistory<T>` contains one undo stack and one redo stack.

When a new command is executed:

1. It is pushed onto the undo stack.
2. The redo stack is cleared.

During undo, the command moves from undo to redo. During redo, it moves back
from redo to undo.

### Shared undo order

The users have independent histories, but commands must be undone in reverse
global order.

Suppose User A edits the document and User B then makes another edit. User A
cannot immediately undo the older command because User B's later command may
depend on the changed positions. User B must undo first.

This restriction keeps text positions valid without requiring a complex
position-transformation algorithm.

### Conflict detection

Each command provides its starting position and affected length. For two
half-open ranges:

```text
[firstStart, firstEnd)
[secondStart, secondEnd)
```

the ranges overlap when:

```text
firstStart < secondEnd && secondStart < firstEnd
```

A conflict is reported when the new command overlaps the latest active command
and the commands belong to different users.

### Conflict resolution

The editor uses **last-write-wins**:

1. The newer command is executed.
2. Its result remains in the document.
3. The activity log marks the command as a conflict.

This policy is deterministic and suitable for a small educational simulation.

### File synchronization

The current document is stored both:

- In memory as a `TextBuffer`
- On disk as `shared_document.txt`

After insert, delete, replace, undo, redo, or session loading, the application
opens the file with `ofstream` and writes the current buffer.

## Live Demonstration

### Setup

1. Open `shared_document.txt` in VS Code.
2. Keep VS Code on the left and PowerShell on the right.
3. Run:

```powershell
.\collaborative_editor.exe
```

The initial file contains:

```text
Hello World
```

### Step 1: User A inserts text

Choose:

```text
2
A
11
!
```

The file changes from:

```text
Hello World
```

to:

```text
Hello World!
```

### Step 2: User B replaces text

Choose:

```text
4
B
6 5
C++
```

The file becomes:

```text
Hello C++!
```

### Step 3: Undo

Choose:

```text
5
B
```

The file returns to:

```text
Hello World!
```

### Step 4: Redo

Choose:

```text
6
B
```

The file becomes:

```text
Hello C++!
```

After each insert, delete, replace, undo, or redo, the console prints:

```text
File updated: shared_document.txt
```

### Step 5: Display internal state

Choose option `7` to display:

- Current shared document
- Document filename
- User A undo and redo stack sizes
- User B undo and redo stack sizes

Choose option `8` to display the complete linked-list activity log.

### Step 6: Demonstrate validation

Try inserting text at an invalid position:

```text
2
A
100
Test
```

The application catches the error without terminating:

```text
[ERROR] Invalid insert position.
```

## Interactive Menu

```text
1. Run automatic simulation
2. Insert text
3. Delete text
4. Replace text
5. Undo
6. Redo
7. Display document and stacks
8. Display activity log
9. Save session summary
10. Load session summary
0. Exit
```

Text positions use zero-based indexing.

## Build

### Using g++

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o collaborative_editor.exe
```

### Using CMake

```powershell
cmake -S . -B build
cmake --build build
```

## Run

Interactive application:

```powershell
.\collaborative_editor.exe
```

Automatic simulation:

```powershell
.\collaborative_editor.exe --demo
```

Automated tests:

```powershell
.\collaborative_editor.exe --self-test
```

`run_demo.bat` can also be used to compile and run the automatic simulation.

## Persistence

The project uses two types of files:

| File | Purpose |
|---|---|
| `shared_document.txt` | Stores the current editable document |
| User-selected session file | Stores the final document and activity log |

Loading a session restores its saved document and activity log. Undo and redo
stacks are cleared because the session file is a summary rather than a complete
command-history serialization.

## Error Handling

`EditorError` is used for:

- Invalid users
- Invalid positions
- Invalid delete or replace ranges
- Empty undo and redo stacks
- Incorrect shared undo order
- File opening and writing failures
- Invalid session file formats

The menu catches exceptions and displays an error without closing the program.

## Testing

Run:

```powershell
.\collaborative_editor.exe --self-test
```

The automated checks cover:

- Insert
- Undo
- Redo
- Replace
- Delete
- Invalid-position exception

## Complexity

Let `n` be the document length and `m` be the number of activity records.

| Operation | Complexity |
|---|---:|
| Stack push/pop | Amortized `O(1)` |
| Conflict check | `O(1)` |
| String insert | `O(n)` |
| String delete | `O(n)` |
| String replace | `O(n)` |
| Display activity log | `O(m)` |
| Rewrite document file | `O(n)` |

## Project Structure

```text
collaborative_editor/
|-- main.cpp
|-- CMakeLists.txt
|-- run_demo.bat
|-- shared_document.txt
|-- demo_session.txt
|-- PROJECT_REPORT.md
|-- sample_output.txt
`-- README.md
```

## Team Responsibilities

### Core editor

- Text buffer and input validation
- Command hierarchy
- Template stacks
- Undo and redo implementation

### Collaboration and simulation

- Two-user coordination
- Global command order
- Conflict detection
- File synchronization
- Activity log, menu, and demonstration

Both sections use shared interfaces, so each team member should understand the
complete operation flow.

## Limitations

- The simulation is local and does not use networking.
- Operations are processed sequentially rather than concurrently.
- Conflict detection compares only with the latest active command.
- Undo must follow reverse global order.
- Session summaries do not reconstruct undo and redo stacks.
- The complete document file is rewritten after every operation.
- It does not implement operational transformation or CRDTs.

## Future Enhancements

- Line and column based editing
- Search and replace
- Multiple document support
- Complete command-history serialization
- Manual conflict-resolution choices
- Graphical user interface
- Socket-based multi-computer editing
- Operational transformation or CRDT-based synchronization

## License

This project is provided for educational use.
