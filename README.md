# ASCII Modern Art - Shared Memory & Semaphores (C)

A concurrent C program that generates randomized ASCII "modern art" using POSIX shared memory and binary semaphores to coordinate a parent and child process.

---

## Overview

The child process generates a random run-length encoded (RLE) sequence of character blocks and stores it in shared memory. The parent process reads that data and renders it as ASCII art at a randomly chosen line width. A semaphore set of size 2 synchronizes access so the parent never reads before the child has finished writing.

---

## How It Works

### Data Model - Shared Memory

A single struct stored in the shared memory segment:

```c
typedef struct {
    int  numBlocks;           // total number of blocks (10–20)
    int  lengths[MAX_BLOCKS]; // length of each block   (2–10 chars)
    char chars[MAX_BLOCKS];   // character for each block ('a'–'z')
} shm_data;
```

This is run-length encoding: instead of storing every character, the struct stores `(length, character)` pairs. For example, `(3, 'b')` means output `bbb`. Line breaks are not stored - they are determined at render time by the parent's randomly chosen width.

### Semaphore Protocol

A semaphore set of size 2 controls the handshake:

| Semaphore | Represents | Initial Value |
|-----------|-----------|---------------|
| `sem[0]` | Child | 1 (available) |
| `sem[1]` | Parent | 0 (locked) |

```
Child                          Parent
─────                          ──────
reserveSem(0)  ←─ available    
  generate blocks              
  write to shm                 
releaseSem(1)  ──────────────► unblocks
                               reserveSem(1)
                               read shm, render art
                               releaseSem(0)
```

### Child Process
1. Attaches the shared memory segment
2. Seeds `rand()` with `time(NULL) ^ getpid()`
3. Reserves semaphore 0 (child)
4. Generates `numBlocks` (10–20) and fills `lengths[]` and `chars[]`
5. Releases semaphore 1 (unblocks parent)
6. Detaches shared memory

### Parent Process
1. Attaches the shared memory segment
2. Seeds `rand()` with `time(NULL) ^ getpid()` (different seed than child)
3. Reserves semaphore 1 (waits for child to finish writing)
4. Picks a random display width (10–15)
5. Iterates over all `(length, character)` pairs, printing each character and inserting a newline every `width` characters
6. Releases semaphore 0
7. Detaches shared memory

### Main
After both processes finish, `main` cleans up all IPC resources:

```c
semctl(semid, 0, IPC_RMID);   // delete semaphore set
shmctl(shmid, IPC_RMID, NULL); // delete shared memory segment
```

---

## Files

| File | Description |
|------|-------------|
| `skelShm-1.c` | Main program - child/parent logic, `main()` |
| `binary_sem.h` | Binary semaphore helpers: `reserveSem`, `releaseSem`, `set_sem_value` |
| `semun.h` | `union semun` definition (required on Linux where it is not provided by default) |

---

## Build & Run

```bash
gcc -o ascii_art skelShm-1.c
./ascii_art
```

No external libraries required. Requires a POSIX-compatible system (Linux).

---

## Example Output

```
mnnnoooppp
qqrrrssstu
uuvvvwwwxx
xyyyzzzaaa
bbbcccdddee
```

Each run redraws completely differently - the number of blocks, their lengths, characters, and the line width are all randomized each execution.

---

## Key Concepts

**Shared Memory (`shmget` / `shmat` / `shmdt` / `shmctl`)** - a region of memory accessible by multiple processes. Faster than pipes or files for inter-process data sharing but requires explicit synchronization.

**Binary Semaphores (`semget` / `semop` / `semctl`)** - used here as a two-slot mutex. `reserveSem` decrements by 1 (blocks if already 0); `releaseSem` increments by 1 (unblocks a waiting process).

**Run-Length Encoding (RLE)** - a simple compression scheme where consecutive identical values are stored as a `(count, value)` pair rather than repeating the value. Used here to compactly represent the ASCII art pattern in shared memory.

**`IPC_PRIVATE`** - a special key that guarantees a new, unique IPC object is created rather than looking up an existing one. Safe for parent-child communication since the ID is inherited across `fork()`.

---

## Author

**Christina Barefoot**
B.S. Cybersecurity and Operations | Mississippi State University
