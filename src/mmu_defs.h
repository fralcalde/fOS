#ifndef __MMU_DEFINITIONS_H
#define __MMU_DEFINITIONS_H

// Definitions for page frame protection
#define PROT_READ 0x1  /* page can be read */
#define PROT_WRITE 0x2 /* page can be written */
#define PROT_EXEC 0x4  /* page can be executed */

#define MAP_SHARED 0x01    /* Share changes */
#define MAP_PRIVATE 0x02   /* Changes are private */
#define MAP_ANONYMOUS 0x20 /* don't use a file */

#endif // !__MMU_DEFINITIONS_H
