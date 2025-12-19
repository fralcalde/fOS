# Memory Layout

The system uses 4 KB paging.

| Area                | Physical address | Virtual address |
| ------------------- | ---------------- | --------------- |
| Kernel space start  | 0x1_000          | 0x1_000         |
| Kernel free pages   | 0x100_000        | 0x100_000       |
| Kernel space end    | 0x300_000        | 0x300_000       |
| User free pages     | 0x300_000        | 0x300_000       |
| User free pages end | 0x11_000_000     | 0x11_000_000    |
| On demand page      | 0x11_000_000     | 0x7_000_000     |

## Kernel space

The kernel space memory addresses use identity mapping.

| Area                     | Start     | End       |
| ------------------------ | --------- | --------- |
| -                        | 0x0       | 0x1_000   |
| Bootsector               | 0x1_000   | 0x1_200   |
| Kernel code              | 0x1_200   | 0x18_000  |
| Task A                   | 0x18_000  | 0x1a_000  |
| Task B                   | 0x1a_000  | 0x1c_000  |
| Task Idle                | 0x1c_000  | 0x1d_000  |
| Task ASH                 | 0x1d_000  | 0x1f_000  |
| -                        | 0x1f_000  | 0x23_000  |
| Shared page              | 0x23_000  | 0x24_000  |
| Kernel stack             | 0x24_000  | 0x25_000  |
| Kernel page directory    | 0x25_000  | 0x26_000  |
| Kernel page table        | 0x26_000  | 0x27_000  |
| Task blocks              | 0x27_000  | 0x28_000  |
| Kernel free pages bitmap | 0x28_000  | 0x29_000  |
| User free pages bitmap   | 0x29_000  | 0x30_000  |
| -                        | 0x30_000  | 0x100_000 |
| Video memory             | 0xa0_000  | 0xc0_000  |
| BIOS memory              | 0xc0_000  | 0x100_000 |
| Kernel free pages        | 0x100_000 | 0x300_000 |

## Task space

| Area                      | Physical     | Virtual     |
| ------------------------  | ------------ | ----------- |
| Kernel                    | 0x0          | 0x0         |
| Task A                    | 0x18_000     | 0x8_000_000 |
| Task B                    | 0x1a_000     | 0x8_000_000 |
| Task ASH                  | 0x1d_000     | 0x8_000_000 |
| Kernel end                | 0x300_000    | 0x300_000   |
| Allocable free pages      | 0x300_000    | 0x300_000   |
| Task virtual space bitmap | Allocated    | 0x400_000   |
| Task's code               | Code's Phys  | 0x8_000_000 |
| Task's stack              | Allocated    | 0x8_002_000 |
| Shared page               | 0x23_000     | 0x8_003_000 |
| On demand page            | 0x11_000_000 | 0x7_000_000 |

We know each task's virtual space pages' bitmap is located at 0x400_000 because
it is the first thing allocated at the task's start.
Then the corresponding bits for the task's code, stack, shared page and
on-demand page are set in the virtual space bitmap.

So the virtual space bitmap for each task initializes with 6 bits set. Meaning
6 used pages.

All subsequent allocations are defined in order from address 0x401_000.
