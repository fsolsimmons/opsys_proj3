# FAT32 File System Utility

A simple Shell-like interface for interacting with FAT32 `.iso` files.

## Group Members
- **Niko Krinos**: jdk23e@fsu.edu
- **Austin Works**: aw20b@fsu.edu
- **Mason Simmons**: ms24w@fsu.edu
## Division of Labor

### Part 1: Mounting the Image
- **Responsibilities**: Mount the fat32 file system iso.
- **Assigned to**: Austin Works

### Part 2: Navigation
- **Responsibilities**: Add `cd` and `ls` commands to navigate the files.
- **Assigned to**: Niko Krinos

### Part 3: Create
- **Responsibilities**: Add `mkdir` and `creat` to create files/directories.
- **Assigned to**: Austin Works

### Part 4: Read
- **Responsibilities**: Add `open` `close` `lsof` `lseek` `read` to read files/directories.
- **Assigned to**: Mason Simmons

### Part 5: Update
- **Responsibilities**: Add `write` and `mv` to update files/directories.
- **Assigned to**: Mason Simmons

### Part 6: Delete
- **Responsibilities**: Add `rm` and `rmdir` to remove files/directories.
- **Assigned to**: Niko Krinos

### Extra Credit
- **Responsibilities**: Not Applicable.
- **Assigned to**: Austin Works, Niko Krinos, Mason Simmons

## File Listing
```
filesys/
│
├── src/
│ ├── lexer.c
│ ├── fat32.c
│ ├── main.c
│ ├── create.c
│ ├── update.c
│ ├── read.c
│ ├── nav.c
│ ├── remove.c
│ └── execute.c
│
├── include/
│ ├── lexer.h
│ ├── fat32.h
│ ├── bpb.h
│ ├── execute.h
│ ├── create.h
│ ├── update.h
│ ├── read.h
│ ├── remove.h
│ ├── nav.h
│ └── snde.h
│
├── README.md
└── Makefile
```
## How to Compile & Execute

### Requirements
 - **Compiler**: `gcc`.
 - **Dependencies**: None! Only Standard C Libraries used.

### Compilation
To just compile the code run:
```bash
make
```
This will build the executable in /bin/filesys
### Execution
```bash
make run
```
This will run the program on a file called `fat32.iso` in the current directory.
If you would like to run it on a custom file just run the `filesys` executable with the first parameter being the path to the fat32 iso.

## Considerations
 - This program does not handle long name entries.
