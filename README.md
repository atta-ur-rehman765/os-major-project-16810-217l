# Linux System Administration and Process Management Toolkit

This repository contains a menu-driven C++ project that demonstrates Linux system administration tasks and operating-system process concepts.

## Features

- View system and resource information.
- List, search, and terminate processes.
- Create, list, copy, rename, and delete files and directories.
- Demonstrate process creation with `fork()` and program execution with `exec()`.
- Demonstrate child-process termination, synchronization, orphan processes, and zombie processes.
- View and change file permissions, including common permission presets.
- Explore advanced permission analysis, multiple-child management, and a student-file-processing integration challenge.

## Requirements

- A Linux environment (the project was developed for Kali Linux).
- A C++ compiler such as `g++`.

The program uses POSIX/Linux headers and system calls, so it is not intended to compile natively on Windows.

## Build and run

From the repository directory, run:

```sh
g++ -Wall -o toolkit main.cpp
./toolkit
```

The program displays a main menu. Select a module and follow its prompts; choose the exit option to quit.

## Repository contents

- `main.cpp` — application source code.
- `OS_Major_Project_Report.pdf` — project report.
- `OS_Project_Simple_Slides.pptx` — project presentation.

