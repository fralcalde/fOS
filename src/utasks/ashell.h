#ifndef _A_SHELL_H_
#define _A_SHELL_H_

void handle_input(char *input);
void process_line(char *line);
void print_help(void);
void cmd_echo(char *);
int cmd_execve(const char *path, const char *argv[], const char *envp[]);

#endif // !_A_SHELL_H_
