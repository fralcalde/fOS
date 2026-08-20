#include "../stdio.h"
#include "../types.h"

void utask_test() {
  while (true) {
    printf("print something user task!\n");
  }
}

int main(int argc, char *argv[]) {
  utask_test();
  return 0;
}
