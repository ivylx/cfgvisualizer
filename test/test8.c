#include <stdio.h>
#include <stdlib.h>
int main() {
    int *arr;
    int n = 5, new_n = 8;

    // Allocate memory for n integers using malloc
    arr = (int*)malloc(n * sizeof(int));

    // Check if memory allocation was successful
    if (arr == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }
    // Initialize the allocated memory with values
    for (int i = 0; i < n; i++) {
        arr[i] = i + 1;
    }

    // Resize the allocated memory to hold 8 integers
    arr = (int*)realloc(arr, new_n * sizeof(int));

    // Check if reallocation was successful
    if (arr == NULL) {
        printf("Memory reallocation failed!\n");
        return 1;
    }

    // Initialize new elements (index 5 to 7)
    for (int i = n; i < new_n; i++) {
        arr[i] = i + 1;
    }

    // Print the updated values
    for (int i = 0; i < new_n; i++) {
        printf("%d ", arr[i]);
    }

    // Free the allocated memory
    free(arr);
    return 0;
}