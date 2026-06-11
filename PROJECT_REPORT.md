# Project Report

## Title

**Two-User Collaborative Text Editor with Undo, Redo, and Conflict Detection**

## Abstract

This C++ console project simulates two users editing one shared text document.
The shared document is stored in the real file `shared_document.txt`, which is
rewritten after every editing, undo, and redo operation.
It supports insert, delete, replace, undo, and redo operations. Each user has a
separate command history. When consecutive users edit overlapping text ranges,
the program reports a conflict and applies a last-write-wins rule. The project
also stores an activity log in a linked list and saves or loads session
summaries using files.

## Problem statement

Extend the syllabus topic "text editor simulation with undo and redo" into a
two-user simulation while keeping the implementation understandable and using
the C++ concepts taught in the course.

## Objectives

1. Implement a menu-driven text editor simulation.
2. Demonstrate abstraction, inheritance, and polymorphism.
3. Create generic undo and redo stacks using templates.
4. Maintain separate histories for User A and User B.
5. Detect simple overlapping edits.
6. Demonstrate linked lists, containers, iterators, exceptions, and file I/O.

## Working procedure

1. The `TextBuffer` stores one shared string.
2. A user selects insert, delete, or replace.
3. The editor creates the matching derived `Command` object.
4. The new command range is compared with the latest active edit.
5. If the users differ and the ranges overlap, a conflict is printed.
6. The command modifies the shared buffer.
7. It is pushed onto that user's undo stack and the global-order stack.
8. Undo reverses the latest shared command and moves it to redo.
9. Redo executes the command again.
10. Every action is appended to the linked-list activity log.

## Conflict algorithm

For two ranges:

```text
[firstStart, firstEnd)
[secondStart, secondEnd)
```

They overlap when:

```text
firstStart < secondEnd && secondStart < firstEnd
```

If the users differ, the new edit is marked as a conflict. Because the new
command executes last, it becomes the winner.

## Test cases

| Test | Expected result |
|---|---|
| Valid insertion | Text appears at the selected position |
| Undo insertion | Inserted text is removed |
| Redo insertion | Text appears again |
| Replacement | Selected text changes |
| Deletion | Selected characters are removed |
| Invalid position | Exception is caught and displayed |
| Overlapping user edits | Conflict message appears |
| Save/load | Final document and activity log are restored |

## Complexity

- Stack push/pop: `O(1)` amortized
- Conflict check: `O(1)`
- String insert/delete/replace: `O(n)`
- Displaying `m` log entries: `O(m)`

## Conclusion

The project satisfies the required undo/redo editor topic while adding a
distinct two-user simulation. Its design uses each syllabus concept for a clear
reason and remains short enough for both team members to explain line by line.
