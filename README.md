# Shell

A lightweight C shell project built to review systems programming basics and adapt a classic Unix-style shell to Windows.

## Base

Originally inspired by Stephen Brennan's tutorial: [Write a Shell in C](https://brennan.io/2015/01/16/write-a-shell-in-c/).

## Project Structure
```
Shell
├── include/
│   ├── builtins.h
│   ├── console.h
│   ├── executor.h
│   ├── parser.h
│   └── utils.h
├── src/
│   ├── builtins.c
│   ├── console.c
│   ├── executor.c
│   ├── main.c
│   ├── parser.c
│   └── utils.c
└── Makefile
```

## Builtin Commands

| Command | Description | Status
| :--- | :--- | :-- 
| `cd` | Change the current working directory | No flags |
| `ls` | List directory contents | No flags |
| `mkdir` / `rmdir` | Create or remove an empty directory | No flags |
| `touch` | Create an empty file or update its timestamp | No flags |
| `cp` / `mv` / `rm` | Copy, move/rename, or remove files | No flags |
| `cat` | Print file contents to standard output | No flags |
| `head` / `tail` | Output the first or last lines of a file | No flags |
| `grep` | Search for matching lines in text or files | No flags |
| `sort` | Sort lines of text files | No flags |
| `wc` | Print line, word, and byte counts | Different behavior regarding '\n' |
| `top` | Display running processes and resource usage | Missing columns and some data |
| `clear` | Clear the console screen | No flags |
| `help` / `exit` | Show usage info or exit the shell | Help not helpful yet |

## Licence
This project is dedicated to the public domain under [The Unlicense](LICENSE.md).