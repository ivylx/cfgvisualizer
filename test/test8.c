#include <stdio.h>
#include <stdlib.h>
int main() {
    int *arr; // Pointer to hold the base address of allocated memory
    int n = 5;
    // Allocate memory for n integers using malloc
    arr = (int*)malloc(n * sizeof(int));
    // Check if the memory allocation was successful
    if (arr == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }
    // Initialize the allocated memory with some values
    for (int i = 0; i < n; i++) {
        arr[i] = i + 1; // Assign values 1, 2, 3, 4, 5 to the array
    }
    // Print the values
    for (int i = 0; i < n; i++) {
        printf("%d ", arr[i]);
    }
    // Free the allocated memory
    free(arr);
    return 0;
}