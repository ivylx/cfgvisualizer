#include <stdio.h>
#include <stdlib.h>

int main() {
    char *line = NULL;    // NULL pointer ensures getline allocates memory
    size_t len = 0;
    ssize_t read;

    // First call to getline — should trigger heap allocation
    // Your instrumentation should detect and log this
    read = getline(&line, &len, stdin);

    // Second call to getline — reuses existing buffer
    // The logging call should not trigger a new allocation UNLESS the new 
    // input is larger than the current `len`
    read = getline(&line, &len, stdin);

    // Clean up the allocated buffer
    free(line);

    return 0;
}
