#include <stdio.h>

int g_buf[4];

int main() {
    g_buf[0] = 10;
    g_buf[1] = 20;
    g_buf[2] = 30;
    g_buf[3] = 40;
    g_buf[4] = 99; // global buffer overflow
    printf("%d\n", g_buf[4]);
    return 0;
}
