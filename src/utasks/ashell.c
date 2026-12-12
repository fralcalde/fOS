#include "ashell.h"
#include "../unistd.h"
#include "lib/malloc.h"
#include "lib/stdio.h"
#include "lib/string.h"

// Character definitions
#define CHAR_BACKSPACE '\b'
#define CHAR_NEWLINE '\n'

// Built-in commands
#define CMD_HELP "help"
#define CMD_ECHO "echo"
#define CMD_EXIT "exit"

#define GREETING "Welcome to ASH v0.0.1"
#define GREETING_HELP "Type '" CMD_HELP "'."
#define PROMPT "$> "

#define LINE_SIZE 256
#define TOKEN_DELIMITERS " "

int main(int argc, char *argv[]) {
  char *input = malloc(2 * sizeof(char));
  memset(input, '\0', 2);
  char *line = malloc(LINE_SIZE * sizeof(char));
  memset(line, '\0', LINE_SIZE * sizeof(char));

  printf("%s\n", GREETING);
  printf("%s\n", GREETING_HELP);
  printf("%s", PROMPT);

  while (true) {
    syscall_read(STDIN_FILENO, input, 1);

    switch (*input) {
    case '\0':
      break;

    case CHAR_NEWLINE:
      // printf("\nLine: %s\n", line);
      // handle_input(line);
      printf("%s", input);
      process_line(line);
      memset(line, '\0', LINE_SIZE);
      printf(PROMPT);
      break;

    // The terminal will remove characters but the backspace characters will
    // stay in memory. We have to remove them from the line.
    case CHAR_BACKSPACE:
      if (strlen(line) > 0) {
        printf("%s", input);
        strbackspace(line);
      }
      break;

    default:
      printf("%s", input);
      strcat(line, input);
    }

    memset(input, '\0', 2);
  }

  return 0;
}

void _start() {
  int res = main(0, NULL);
  syscall_exit();
}

void handle_input(char *input) {
  size_t len = strlen(input);
  char *end = input + len;

  // tokenize it
  while (input < end) {
    char *tok = strtok(input, TOKEN_DELIMITERS);
    printf("Token: %s\n", tok);
    input += strlen(tok) + 1;
  }
}

void process_line(char *line) {
  size_t len = strlen(line);

  if (len == 0) {
    return;
  }

  char *first_token = strtok(line, TOKEN_DELIMITERS);

  if (strcmp(first_token, CMD_HELP) == 0) {
    print_help();
    return;
  }

  if (strcmp(first_token, CMD_ECHO) == 0) {
    char *msg = line + strlen(first_token) + 1;
    printf("%s\n", msg);
    return;
  }

  if (strcmp(first_token, CMD_EXIT) == 0) {
    printf("Bye bye.");
    syscall_exit();
  }

  printf("ASH: Unrecognized command '%s'. Try '" CMD_HELP "'.\n", first_token);
}

void print_help() {
  printf("ASH Commands:\n");
  printf("\t" CMD_HELP "\n");
  printf("\t\tPrints this helpful message.\n");
  printf("\t" CMD_ECHO " <msg>\n");
  printf("\t\tPrints <msg> back into the standard output.\n");
  printf("\t" CMD_EXIT "\n");
  printf("\t\tKills this shell.\n");
}
