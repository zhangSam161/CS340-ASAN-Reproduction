#include <stdio.h>

int main() {
    int buf[4];
    buf[0] = 1;
    buf[1] = 2;
    buf[2] = 3;
    buf[3] = 4;
    buf[5] = 1234; // stack buffer overflow
    printf("%d\n", buf[5]);
    return 0;
}
