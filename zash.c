#include <stdio.h>
#include <stdlib.h>

// 1. Поиск наименьшего натурального делителя числа n (отличного от 1)
int F1(int n) {
  int i;
  for (i = 2; n % i != 0; i++)
    ;
  return i;
}

// 4. Проверка числа a на простоту (1 — простое, 0 — составное)
int F4(int a) {
  int n;
  for (n = 2; n < a; n++) {
    if (a % n == 0)
      break;
  }
  if (n == a)
    return 1;
  return 0;
}

// 1. Разворот строки
void F1_str(char c[]) {
  int i, j;
  for (i = 0; c[i] != '\0'; i++)
    ;
  for (j = 0, i--; i > j; i--, j++) {
    char s = c[i];
    c[i] = c[j];
    c[j] = s;
  }
}

// 4. Подсчёт слов через пробелы
int F4_str(const char c[]) {
  int i, old, nw;
  for (i = 0, old = 0, nw = 0; c[i] != '\0'; i++) {
    if (c[i] == ' ')
      old = 0;
    else {
      if (old == 0)
        nw++;
      old = 1;
    }
    if (c[i] == '\0')
      break;
  }
  return nw;
}

// double s, sn;
// int n;
// for (s = 0, sn = 1, n = 1; fabs(sn) > eps; n++) {
//   s += sn;
//   sn = -sn * x / n;
// }
// for (s = 0, sn = x, n = 1; fabs(sn) > eps; n += 2) {
//  s += sn;
//   sn = sn * x / (n * (n + 1));
// }

// 1.  цикл слиянием (n logn)
void sort_1(int A[], int n) {
  int *B = (int *)malloc(n * sizeof(int));
  int i1, i2, j, s, k;
  for (s = 1; s < n; s *= 2) {
    for (k = 0; k < n; k += 2 * s) {
      for (i1 = k, i2 = k + s, j = k; j < n && j < k + 2 * s; j++) {
        if (i2 >= n || i2 == k + 2 * s || (i1 != k + s && A[i1] < A[i2]))
          B[j] = A[i1++];
        else
          B[j] = A[i2++];
      }
    }
    for (j = 0; j < n; j++)
      A[j] = B[j];
  }
  free(B);
}

// 4. Шелл погружением квадрат
void sort_4(int A[], int n) {
  int m, k, i, j;
  for (m = 1; m < n; m *= 2)
    ;
  for (m /= 2; m != 0; m /= 2)
    for (k = 0; k < m; k++)
      for (i = k + m; i < n; i += m)
        for (j = i; j >= m && A[j] < A[j - m]; j -= m) {
          int cc = A[j];
          A[j] = A[j - m];
          A[j - m] = cc;
        }
}

int main(void) {
  char s[] = "hello";
  F1_str(s);

  printf("F1() = %d\n", F1(13));
  printf("F4() = %d\n", F4(19));
  printf("F1_str = %s\n", s);
  printf("F4_str = %d\n", F4_str("Привет как дела"));

  int a1[] = {5, 2, 8, 1, 9, 3};
  int a4[] = {5, 2, 8, 1, 9, 3};

  sort_1(a1, 6);
  sort_4(a4, 6);
  printf("%d\n%d\n", sort_1, sort_4);

  return 0;
}
