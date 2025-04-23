#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A function that directly calls malloc
char* allocate_buffer(size_t size) {
    printf("Directly allocating %zu bytes\n", size);
    return (char*)malloc(size);
}

// A function that uses a library function that indirectly calls malloc
char* duplicate_string(const char* input) {
    printf("Duplicating string: \"%s\"\n", input);
    return strdup(input);  // strdup uses malloc internally
}

// A function that uses another library function that allocates memory
char** split_string(const char* input, const char* delimiter, int* count) {
    printf("Splitting string: \"%s\" by delimiter \"%s\"\n", input, delimiter);
    
    // Count how many tokens we'll have
    int num_tokens = 1;
    for (const char* p = input; *p; p++) {
        if (*p == delimiter[0]) num_tokens++;
    }
    
    // Allocate array of pointers
    char** result = (char**)malloc(sizeof(char*) * num_tokens);
    
    // Make a copy of the input string since strtok modifies it
    char* input_copy = strdup(input);
    
    // Split the string
    int i = 0;
    char* token = strtok(input_copy, delimiter);
    while (token != NULL) {
        result[i] = strdup(token);
        token = strtok(NULL, delimiter);
        i++;
    }
    
    *count = i;
    free(input_copy);  // Clean up the temporary copy
    
    return result;
}

// Function to free the result of split_string
void free_string_array(char** array, int count) {
    for (int i = 0; i < count; i++) {
        free(array[i]);
    }
    free(array);
}

int main() {
    printf("Starting memory allocation test program\n");
    
    // Test direct malloc
    char* buffer = allocate_buffer(100);
    strcpy(buffer, "Hello, World!");
    printf("Buffer content: %s\n\n", buffer);
    
    // Test strdup (indirect malloc)
    char* duplicate = duplicate_string("This is a test string that will be duplicated");
    printf("Duplicated string: %s\n\n", duplicate);
    
    // Test a more complex function with multiple allocations
    int count;
    char** tokens = split_string("apple,banana,cherry,date,elderberry", ",", &count);
    
    printf("Split into %d tokens:\n", count);
    for (int i = 0; i < count; i++) {
        printf("  %d: %s\n", i, tokens[i]);
    }
    
    // Clean up
    free(buffer);
    free(duplicate);
    free_string_array(tokens, count);
    
    printf("\nAll memory freed. Test complete.\n");
    return 0;
}