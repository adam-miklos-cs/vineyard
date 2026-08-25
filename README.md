# Vineyard Registry System

A command-line based Vineyard Registry System written in C. This project was developed as an Operating Systems school project to demonstrate fundamental OS concepts such as file I/O, process creation, inter-process communication (IPC) with pipes, and signal handling in POSIX-compliant environments.

## Features

- **CRUD Operations**: Manage a binary file-based database of vineyard records. You can Add, Read (list all, by location, by type), Update, and Delete records.
- **Inter-Process Communication (IPC)**: The "Start prevention" feature utilizes `fork()` to spawn child processes, anonymous pipes (`pipe()`) to stream data between processes, and POSIX signals (`SIGUSR1`, `SIGUSR2`) to synchronize process states.

## Architecture

The project consists of three main C files:
- `main.c`: Handles the command-line interface, user input, and the core IPC logic for the prevention system.
- `manager.c`: Implements the underlying database management (File I/O) using standard POSIX file descriptors and operations (`open`, `read`, `write`, `lseek`).
- `manager.h`: Defines the core data structures and function prototypes.

### The "Start Prevention" Mechanism

This feature is the core OS component of the project. It simulates an automated dispatch system:
1. The main process (Inspector) blocks `SIGUSR1` and `SIGUSR2` and sets up two pipes.
2. It forks two child processes: a **Destructor** and a **Preventer**.
3. The child processes send a readiness signal (`SIGUSR1` or `SIGUSR2`) back to the parent and then block waiting for data on their respective pipes.
4. The Inspector waits using `sigwait()` until both child processes have reported ready.
5. The Inspector then iterates through all active vineyard records.
   - If a vineyard has $\geq 30\%$ damage, its data is streamed via pipe to the Destructor.
   - If a vineyard has $< 30\%$ damage, its data is streamed via pipe to the Preventer.
6. The children process the incoming stream, print notices to the terminal, and exit when the pipes are closed by the parent.
7. The Inspector calls `waitpid()` to ensure successful cleanup of the child processes.

## Usage

### Compilation

You can compile the project using standard `gcc` or `clang`:

```bash
gcc main.c manager.c -o vineyard
```

### Running

Execute the compiled binary:

```bash
./vineyard
```

This will launch the interactive CLI menu:

```text
=== VINEYARD REGISTRY SYSTEM ===
1. Add new record
2. List all records
3. List records by location
4. List records by type
5. Update an existing record
6. Delete a record
================================
7. Start prevention
================================
8. Exit
```

### Data Storage

The program automatically creates and maintains a binary file named `data` in the same directory as the executable to persist the registry across sessions. Deleted records are marked via a tombstone flag (`is_deleted`) rather than being removed from the file.

## Platform Compatibility

This project relies on POSIX system calls and therefore requires a UNIX-like environment (Linux, macOS, WSL) to compile and run.
