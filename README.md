# fOS

Multi-tasking IA32 kernel. Protected mode. 4KB paging enabled. Multiboot2
compliant.

## Requirements

To build the kernel you need the following:

### Debian / Ubuntu

```bash
apt install git make gcc nasm grub-common xorriso qemu-system gdb
```

## Quickstart

Clone the repository and run `make`

```bash
git clone git@github.com:fralcalde/fOS.git
cd fOS
make
```

The user can select which task to show on the screen by tapping on the `<TAB>`
key. The keyboard input will be directed to the selected task's input file.

## Objective

To expand on the micro-kernel developed during the course of "Arquitectura y
Organización del Computador" (AyOC).

The topics on which I found an interest are:

- Ability to end task execution and de-schedule them.
- A memory management unit with the ability to re-use freed resources.
- A task block (a la linux's process blocks) that tracks important task details
like used memory and currently opened files.
- A simple virtual file system to abstract the idea of a file. Allowing me to
treat the keyboard and the terminal like files and having a "standard input"
and "standard output" for each task.
- A single entry vector for all syscalls. Like linux.
- A program launcher capable of reading ELF files, mapping code in memory
and finally launching a new task based on it.
- A shell that can run tasks at user's will. (WIP)

### Other goodies, improvements and changes

- Tasks can use ALL of the screen (78x25. We reserve the first and last line
for showing internal kernel data).
- Memory layout changes.
- New keyboard driver.
- New terminal driver.
- Spinlocks (which are NOT used properly along the codebase).
