#include <assert.h>
#include <stdio.h>

int main(void) {
  // int arr[2] = {10, 20};
  // int *px = arr;

  // px++;

  // printf("Адрес: %p, Значение: %d\n", (void *)px, *px);

  // return 0;s
  int x = 10;
  int *px = &x;
  px++;

  printf("%d\n %d\n", *px, x);
}
