# Student Record Management System

A menu-driven console application written in C (C11) to add, view, modify, delete, sort and save student records.

## Features
- Add records, with roll numbers assigned automatically from 101
- Display all records, or in reverse order (newest first)
- Modify name or percentage, searching by roll number or name
- Delete by roll number or name, with confirmation
- Sort by name (A–Z, case-insensitive) or percentage (highest first) without changing the stored order
- Save to and load from `student.txt`

## Build and run
Requires GCC or any C11 compiler.

```bash
gcc -std=c11 -Wall -Wextra -pedantic student_record_management_system.c -o srms
./srms          # Windows: srms.exe
```

## Main menu
| Key | Action |
|-----|--------|
| A | Add new student record |
| D | Delete student record |
| M | Modify student record |
| S | Show all records |
| T | Sort records |
| R | Show records in reverse order |
| V | Save records |
| E | Exit (save, discard or cancel) |

Keys are not case-sensitive.

## Data file
`student.txt` is read from the current directory at startup. Each line is one record:

```
101|Ravi|88.50
102|Anu|92.00
```

Changes are written only when you choose **V**, or **S** on exit.

## Input rules
- Name: one word, up to 49 characters
- Percentage: 0 to 100
- Maximum records: 500

## Known limitations
- A name containing `|` is accepted but the record is skipped on the next load, and lost if you then save.
- If input ends (Ctrl+D, or Ctrl+Z on Windows) inside the Sort menu, the program loops forever.
- Names longer than 49 characters are cut off without a warning.
- Name search returns only the first match; use the roll number for duplicates.
- If the highest roll number is deleted and saved, it is reused after restart.
- Saving overwrites `student.txt` directly, so an interrupted save can lose data.
