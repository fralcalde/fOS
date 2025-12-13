# fOS

Multi-task IA32 kernel. Protected mode. 4KB paging enabled.

## Objective

To expand on the kernel developed during the course of "AyOC".
The topics on which I found an interest are:

- A malloc/free style interface so tasks are able to request memory resources.
- A task block (a la linux's process blocks) that tracks important task details
like used memory.
- Ability to select a task and send user input to it via keyboard.
- A shell that can run tasks at user's will.

### Other goodies, improvements and changes

- Tasks can use ALL of the screen (78 x 50 We reserve the first and last line).
- Memory layout design changes. Moved on-demand page. Moved shared memory page.
-

## malloc/free implementation (Page frame allocator)

During the investigation process I reached the conclusion that developing
malloc and free is a big undertaking. So I decided that a simple page frame
allocator is sufficient for now.

I decided to go with a bitmap strategy. For each task 2 bitmaps are working
in unison to manage memory.

A bitmap tracks used and free pages in physical address space.
Another bitmap tracks used and free pages in virtual address space.

If multiple pages are needed to satisfy the user's needs, the allocator assures
that pages are *contiguous in virtual space*. This is not the case for physical
space addresses.

References:

- [Page frame allocator > bitmap](https://wiki.osdev.org/Page_Frame_Allocation#Bitmap).
- [Real malloc used in linux](http://www.malloc.de/en/) to see the real challenge.

## Task block

```c
typedef struct task_block_t {
  task_id id;          // task_id.
  int16_t selector;    // Task gdt selector
  task_state_t state;  // Should the scheduler run this task?
  byte *vspace_bitmap; // Page frame management bitmap.
  size_t used_pages;   // Amount of used pages.
  char stdin;          // Standard input (keyboard)
} task_block_t;
```

