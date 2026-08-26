# fOS

fOS is a multi-task 32 bit kernel for the i386 architecture. It is not supposed
to be a fully working OS, nor the best designed, nor the fastest. It is a
passion learning project.

## Features

The kernel has the following note-worthy features:

- A memory management unit ([MMU](mmu.md)) capable of re-using freed memory pages.
- A task block that tracks task state, used memory and opened files.
- A virtual file system ([VFS](vfs.md)) and two simple file systems implemented.
- A keyboard driver that uses the VFS to write input data.
- A terminal driver that uses the VFS to read output data.
- Spinlocks.
- A syscall pipeline that uses only one interrupt vector (0x80) for all
syscalls.
- Follows the Multiboot2 standard. This means it can be booted by bootloaders
like GRUB.

### Incomplete features

- A program loader capable of starting user tasks from ELF.
- A shell with simple commands like echo and running programs.

## Boot

The kernel follows the Multiboot2 specification, so it can be booted by
bootloaders like GRUB. Just after booting, the `cmain` function from
`kernel.c` file is called. This is the entry point.

At this point, the kernel initializes:

1. Keyboard driver.
2. Terminal driver.
3. The memory management unit (MMU).
4. The task state segment (TSS) structures.
5. The scheduler.
6. The initial tasks.
7. The interrupt descriptor table and loads the IDTR.
8. The PIC and the PIT.
9. Any modules provided by the bootloader.
10. The virtual file system (VFS).
11. The ramdisk module.
12. The initial idle task.

And finally jumps to the idle task selector.
