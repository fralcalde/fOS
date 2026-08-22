# Memory Management Unit

## Description

The memory management unit mantains all the paging structures and provides an
interface to tasks for requesting and freeing memory resources.

In short, the mmu (memory management unit) orchestrates two static bitmaps and
a bitmap for each running task. Each of these bitmaps controls which pages are
free and which are used.

The two static bitmaps represent kernel space and user space each, and the
bitmap for each task represents virtual space pages.

Each bitmap is 4KB (one page) in size, so the number of available pages is
`4 KB * 1024 Bytes * 8 bits = 32768 pages` which translates to 134_217_728 bytes
(128 MB).

Although it is true that 128 MB are available for users, this is not the case
for the kernel. This is due to the
[memory layout](/docs/memory_layout.md#kernel-space) chosen.

> [!CAUTION]
> No safeguards are implemented to stop the mmu from trying to allocate a page
> frame outside the kernel space and using an address reserved for something
> else. If this happens the behaviour is undefined.

## Structures

- Kernel page directory
- Kernel page table
- Kernel page bitmap
- User page bitmap
- Task bitmap

## API

### `mmu_kpfalloc`: Kernel page frame allocate

### `mmu_upfalloc`: User page frame allocate
