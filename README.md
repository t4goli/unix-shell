# Unix Shell

A small Unix-style shell implemented in C. It supports interactive and batch modes, built-in commands, program lookup, redirection, pipelines, and conditional execution.

## Build

```sh
make
```

## Run

```sh
./mysh
./mysh tests/animals.sh
```

## Project Files

- `mysh.c`: shell entry point, interactive mode, and batch mode
- `parse.c` / `parse.h`: tokenization, comments, argument lists, pipelines, redirection, and conditionals
- `exec.c` / `exec.h`: process creation, pipes, redirection, and command execution
- `builtins.c` / `builtins.h`: built-in commands such as `cd`, `pwd`, `which`, `exit`, and `die`
- `util.c` / `util.h`: line reading, path search, and cleanup helpers
- `tests/`: batch-mode test scripts

## Features

- Interactive shell prompt
- Batch script execution
- Search path support for `/usr/local/bin`, `/usr/bin`, and `/bin`
- Built-in commands
- Input and output redirection
- Arbitrary-length pipelines
- Conditional commands using `and` and `or`
- Defined exit behavior for `exit` and `die`
