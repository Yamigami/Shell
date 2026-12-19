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

Any command that is not a builtin is launched as an external program.
Arguments containing spaces can be quoted, e.g. `cat "my file.txt"`.

| Command | Description | Usage |
| :--- | :--- | :--- |
| `cd` | Change the current working directory | `cd <path>` |
| `ls` | List directory contents, with directories and files shown in different colors | `ls [path]` |
| `mkdir` / `rmdir` | Create a directory, or remove an empty directory | `mkdir <path>` / `rmdir <path>` |
| `touch` | Create a file if it does not exist, otherwise update its access and modification times | `touch <file>` |
| `cp` | Copy a file, overwriting the destination if it exists | `cp <source> <destination>` |
| `mv` | Move or rename a file; the destination may be a directory | `mv <source> <destination>` |
| `rm` | Delete a file | `rm <file>` |
| `cat` | Print the contents of a file | `cat <file>` |
| `grep` | Print lines containing a literal pattern, with line numbers and matches highlighted | `grep <pattern> <file>` |
| `sort` | Print the lines of a file in case-insensitive sorted order | `sort <file>` |
| `head` / `tail` | Print the first or last 10 lines of a file | `head <file>` / `tail <file>` |
| `wc` | Print the line, word, and byte counts of a file | `wc <file>` |
| `top` | Interactive process monitor showing PID, name, memory, and CPU usage; scroll with the arrow keys or `j`/`k`, sort by CPU or memory with `c`/`m`, quit with `q` | `top` |
| `clear` | Clear the console screen | `clear` |
| `help` | List the builtin commands | `help` |
| `exit` | Exit the shell | `exit` |

### Current limitations

- Most builtins accept a single operand and no flags yet; adding common
  flags (such as `head -n`) is planned.
- `head` and `tail` always show 10 lines.
- `grep` matches literal text, not regular expressions, and searches one
  file at a time.
- `wc` counts a final line without a trailing newline as a line, unlike
  POSIX `wc`.
- Pipes, redirection, environment variable expansion, command history,
  and tab completion are not supported yet.

## Licence
This project is dedicated to the public domain under [The Unlicense](LICENSE).