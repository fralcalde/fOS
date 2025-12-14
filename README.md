# fOS

Multi-tasking IA32 kernel. Protected mode. 4KB paging enabled.

## Objective

To expand on the micro-kernel developed during the course of "AyOC".
The topics on which I found an interest are:

- Ability to end task execution and de-schedule them.
- A malloc/free style interface so tasks are able to request memory resources.
- A task block (a la linux's process blocks) that tracks important task details
like used memory.
- Ability to select a task and send user input to it via keyboard.
- A shell that can run tasks at user's will.

### Other goodies, improvements and changes

- Tasks can use ALL of the screen (78x50. We reserve the first and last line).
- Memory layout design changes. Moved on-demand page. Moved shared memory page.
- Keyboard input mappings and handling.

## malloc/free implementation (Page frame allocator)

During the investigation process I reached the conclusion that developing
malloc and free is a big undertaking. So I decided that a simple page frame
allocator is sufficient for now.

I decided to go with a bitmap strategy.

There's a bitmap on kernel memory tracking used/free physical pages.
For each task another bitmap is created that tracks which pages are used in
virtual address space for that task.

These two bitmaps work in unison to manage memory.

If multiple pages are needed to satisfy the user's needs, the allocator assures
that pages are *contiguous in virtual space*. This is not the case for physical
space addresses.

So for example:
If the kernel is running 4 tasks, there is a single physical address space
bitmap, and 4 virtual address space bitmaps. One for each task.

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
