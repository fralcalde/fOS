#include "lib/malloc.h"
#include "lib/stdio.h"
#include "lib/string.h"

#define N 25
#define pause 1000

int fibo(int n) {
  if (n == 0) {
    return 0;
  }

  if (n == 1) {
    return 1;
  }

  for (size_t j = 0; j < pause; j++) {
  }

  return fibo(n - 1) + fibo(n - 2);
}

void calculate_fibo(size_t n) {

  for (size_t i = 0; i < n; i++) {
    printf("i = %u \t fibo(i) = %u\n", i, fibo(i));
  }
}

int main(int argc, char *argv[]) {
  printf("Calculate fibonacci up to: %u\n", N);
  calculate_fibo(N);
}

void _start() {
  int res = main(0, NULL);
  syscall_exit();
}
