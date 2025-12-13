#ifndef __TASK_ASH__
#define __TASK_ASH__

#include "../../types.h"

void ash_initialize(void);
void output_prompt(void);
void next_line(void);
void blink_cursor(void);
void handle_input(char *input);
uint32_t tokenize(char **dst, char *src);

#endif // !__TASK_ASH__
