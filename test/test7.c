#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    char input[256];
    if (fgets(input, sizeof(input), stdin) == NULL) {
        printf("Error: Invalid input.");
        return 1;
    }

    size_t len = strlen(input);

    // Allocate memory based on length of input
    char *copy = (char *)malloc(len + 1); // +1 for null terminator
    if (!copy) {
        printf("Error allocating memory");
        return 1;
    }

    memcpy(copy, input, len + 1);

    // Do something trivial with the allocated data (to avoid optimization)
    if (copy[0] == 'x') {
        copy[0] = 'y';
    }

    free(copy);
    return 0;
}
