# Shell

A little shell project for reviewing the basics and adapt it to a Windows platform

## Base

The base of this code was based on https://brennan.io/2015/01/16/write-a-shell-in-c/

## Builtins

### cd
### help
### exit
### ls
### mkdir
### rmdir
### clear
### touch
### cp
### mv
### rm
### cat
### grep

## Changes

### ls

Added the ls command, customized with colors to resemble linux.
Blue - folder
Green - file

### shell_split_line

Changed to handle quotes since Windows folders may have spaces.

## License

[UNLICENSE](https://choosealicense.com/licenses/unlicense/)