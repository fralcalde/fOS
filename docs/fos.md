# fOS

fOS is a multi-task 32 bit kernel for the i386 architecture. It is not supposed
to be a fully working OS, nor the best designed, nor the fastest. It is a
passion learning project.

## High level information

The kernel follows the Multiboot2 specification, so it can be booted by
bootloaders like GRUB. Just after booting, the `cmain` function from
`kernel.c` file is called. This is the entry point.

After booting the kernel initializes:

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
