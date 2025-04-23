#include <stdio.h>
#include <stdlib.h>
int main() {
    int *arr;
    int n = 5;

    // Allocate memory for n integers
    arr = (int*)malloc(n * sizeof(int));

    // Check if memory allocation was successful
    if (arr == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }

    // Use the allocated memory (e.g., initialize it)
    for (int i = 0; i < n; i++) {
        arr[i] = i + 1;
    }

    // Free the allocated memory
    free(arr);

    // Now arr is a dangling pointer; we should set it to NULL
    arr = NULL;

    return 0;
}