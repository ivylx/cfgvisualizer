#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    // Basic use of strdup
    const char *original = "Hello, strdup!";
    char *copy = strdup(original);

    if (copy) {
        printf("Original: %s\n", original);
        printf("Copy: %s\n", copy);
        free(copy);
    } else {
        fprintf(stderr, "strdup failed\n");
    }

    // Another strdup call from a dynamically created string
    char dynamic[100];
    snprintf(dynamic, sizeof(dynamic), "Dynamic string with number: %d", 42);
    char *copy2 = strdup(dynamic);

    if (copy2) {
        printf("Copy2: %s\n", copy2);
        free(copy2);
    }

    // strdup with an empty string
    char *copy3 = strdup("");
    if (copy3) {
        printf("Copy3 (empty string): '%s'\n", copy3);
        free(copy3);
    }

    return 0;
}
