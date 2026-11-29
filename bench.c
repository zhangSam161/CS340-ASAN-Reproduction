#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ITERATIONS 1000000
#define ARRAY_SIZE 1000

int main() {
    clock_t start = clock();
    volatile int sum = 0;
    
    for (int i = 0; i < ITERATIONS; i++) {
        int *arr = (int *)malloc(ARRAY_SIZE * sizeof(int));
        memset(arr, 0, ARRAY_SIZE * sizeof(int));
        for (int j = 0; j < ARRAY_SIZE; j++) {
            arr[j] = j;
            sum += arr[j];
        }
        free(arr);
    }
    
    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    printf("Time: %.4f s (sum=%d)\n", elapsed, sum);
    return 0;
}
