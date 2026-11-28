#include <stdio.h>
#include <stdlib.h>

int main() {
    int *p = (int *)malloc(sizeof(int));
    *p = 100;
    free(p);
    // Use after free
    *p = 200;
    printf("%d\n", *p);
    return 0;
}
