#include <math.h>
#include <stdio.h>

int void_for_2(void);
int void_for_16(void);

int main(void) {
  void_for_2();
  void_for_16();
}

int void_for_2(void) {
  double err = 0.0001;
  double x, y, z, s, sn;
  int n;
  printf("-------------------2------------------\n");
  // Перебираем x(ы) в диапазоне [0.1 до 0.9]
  for (x = 0.1; x <= 0.9; x += 0.1) {
    z = (x - 1) / (x + 1);

    for (s = 0, sn = 2 * z, n = 1; fabs(sn) > err; n++) {
      s += sn;
      sn = sn * z * z * (2 * n - 1) / (2 * n + 1);
    }

    y = log(x);
    printf("x=%.1lf \t sum=%.4lf \t ln(x)=%.4lf \t\n", x, s, y);
  }
  return 0;
}

int void_for_16(void) {
  double err = 0.0001;
  double x, y, s, sn;
  double c0, s0, cn1, sn1, cn, sn_val;
  int n, znak;
  printf("------------------16------------------\n");
  for (x = 0.1; x <= 0.9; x += 0.1) {
    c0 = cos(x);
    s0 = sin(x);
    cn1 = c0;
    sn1 = s0;

    for (s = 0.0, n = 1, znak = 1; (1.0 / n) > err; n++) {
      sn = znak * cn1 / n;
      s += sn;

      znak = -znak;
      cn = cn1 * c0 - sn1 * s0;
      sn_val = sn1 * c0 + cn1 * s0;

      cn1 = cn;
      sn1 = sn_val;
    }

    y = log(2.0 * cos(x / 2.0));
    printf("x=%.1lf \t sum=%.4lf \t f(x)=%.4lf \t\n", x, s, y);
  }
  return 0;
}
