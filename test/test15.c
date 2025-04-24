#include <stdio.h>
#include <stdlib.h>

int main() {
    int num_elements = 5;

    // === Test calloc ===
    int *arr = (int *)calloc(num_elements, sizeof(int));

    if (arr == NULL) {
        fprintf(stderr, "calloc failed\n");
        return 1;
    }

    for (int i = 0; i < num_elements; i++) {
        arr[i] = i * 10;
    }

    for (int i = 0; i < num_elements; i++) {
        printf("calloc arr[%d] = %d\n", i, arr[i]);
    }

    // === Test realloc ===
    int new_num_elements = 10;
    int *realloc_arr = (int *)realloc(arr, new_num_elements * sizeof(int));

    if (realloc_arr == NULL) {
        fprintf(stderr, "realloc failed\n");
        free(arr); // cleanup original array
        return 1;
    }

    // Initialize the new part of the array
    for (int i = num_elements; i < new_num_elements; i++) {
        realloc_arr[i] = i * 10;
    }

    // Print all values to use the memory
    for (int i = 0; i < new_num_elements; i++) {
        printf("realloc arr[%d] = %d\n", i, realloc_arr[i]);
    }

    // Final cleanup
    free(realloc_arr);
    return 0;
}
