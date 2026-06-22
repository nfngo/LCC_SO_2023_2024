# Task Orchestrator

A task orchestration service developed in C for Linux as part of the Operating Systems course.

## Overview

This project implements a client-server task orchestration system capable of receiving, scheduling and executing user tasks in a Linux environment.

Users interact with the system through a command-line client that submits execution requests to a central server (`orchestrator`). The server is responsible for scheduling tasks, executing them, collecting their output and maintaining persistent execution records.

The project was developed entirely in **C**, relying exclusively on **POSIX system calls** for process management, inter-process communication and file handling.

## Main Features

* Client-server architecture.
* Inter-process communication using **named pipes (FIFOs)**.
* Execution of external programs without relying on a shell (`system()`, `bash`, etc.).
* Support for execution of:

  * single programs;
  * Unix-style pipelines (`prog1 | prog2 | prog3`).
* Task scheduling using different scheduling policies:

  * **FCFS (First Come First Served)**
  * **SJF (Shortest Job First)**
* Persistent logging of completed tasks and execution times.
* Task status queries:

  * running tasks;
  * scheduled tasks;
  * completed tasks.
* Redirection of each task's `stdout` and `stderr` to dedicated output files.

## System Architecture

The system follows a classic **client-server model**.

### Client

The client:

* validates command-line arguments;
* creates a private FIFO (`fifo_client_<PID>`);
* sends execution or status requests to the server;
* waits for the server's response;
* terminates after receiving the requested information.

### Server (Orchestrator)

The orchestrator:

* creates a public FIFO used to receive requests from multiple clients;
* assigns unique task identifiers;
* maintains an internal task queue;
* schedules tasks according to the selected policy;
* spawns child processes to execute submitted tasks;
* records execution metadata and task outputs.

The architecture was designed so that the server remains responsive while executing tasks and while answering status requests.

## Operating Systems Concepts Explored

This project provided hands-on experience with several low-level operating system concepts, including:

* Process creation (`fork`)
* Program execution (`exec`)
* Process synchronization and lifecycle management (`wait`, `waitpid`)
* Inter-process communication (FIFOs)
* File descriptor manipulation (`dup`, `dup2`)
* I/O redirection
* Pipes and Unix pipelines
* Concurrent request handling
* Scheduling algorithms
* Persistent storage using low-level file operations
* Signal handling and process termination

## Scheduling Policies

Two scheduling strategies were implemented:

### FCFS (First Come First Served)

Tasks are executed in the order they arrive.

**Advantages**

* Simple and predictable.

**Limitations**

* Long tasks may significantly delay shorter tasks.

### SJF (Shortest Job First)

Tasks with smaller estimated execution times are prioritized.

**Advantages**

* Reduces average waiting time.
* Improves responsiveness for short tasks.

**Limitations**

* Long-running tasks may suffer starvation.

The project also includes experimental evaluation comparing both policies under different workloads.

## Example Usage

Start the orchestrator:

```bash
./orchestrator output_folder 1 SJF
```

Execute a single program:

```bash
./client execute 1000 -u "ls -la"
```

Execute a pipeline:

```bash
./client execute 5000 -p "cat file.txt | grep error | wc -l"
```

Check system status:

```bash
./client status
```

## Technical Constraints

To reinforce understanding of operating system internals, the project was developed under several constraints:

* Only POSIX system calls were used for file manipulation.
* No use of high-level C file APIs (`fopen`, `fprintf`, etc.) except for terminal output.
* No use of shell-based execution (`system`, `bash`, etc.).
* All inter-process communication was implemented manually using FIFOs and pipes.

## What I Learned

Developing this project significantly strengthened my understanding of:

* Linux process management;
* inter-process communication mechanisms;
* process scheduling;
* low-level systems programming in C;
* concurrent system design.

It also provided practical experience designing a non-trivial software system using operating-system primitives rather than high-level libraries.

## Academic Context

Developed for the Operating Systems course.

The project received the grade of 17/20.
