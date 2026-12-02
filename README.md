# FAT32 File System Utility

[Description]

## Group Members
- **Niko Krinos**: jdk23e@fsu.edu
- **Austin Works**: ???@fsu.edu
- **Mason Simmons**: ???@fsu.edu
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
│ └── execute.c
│
├── include/
│ ├── lexer.h
│ ├── fat32.h
│ ├── bpb.h
│ ├── execute.h
│ └── snde.h
│
├── README.md
└── Makefile
```
## How to Compile & Execute

### Requirements
- **Compiler**: e.g., `gcc` for C/C++, `rustc` for Rust.
- **Dependencies**: List any libraries or frameworks necessary (rust only).

### Compilation
For a C/C++ example:
```bash
make
```
This will build the executable in ...
### Execution
```bash
make run
```
This will run the program ...

## Bugs
- **Bug 1**: This is bug 1.
- **Bug 2**: This is bug 2.
- **Bug 3**: This is bug 3.

## Extra Credit
- **Extra Credit 1**: [Extra Credit Option]
- **Extra Credit 2**: [Extra Credit Option]
- **Extra Credit 3**: [Extra Credit Option]

## Considerations
[Description]
