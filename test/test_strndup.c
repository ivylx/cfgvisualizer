#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    const char *original = "This is a test string.";

    // Case 1: strndup with n smaller than string length
    char *copy1 = strndup(original, 4);
    if (copy1) {
        printf("Copy1 (n=4): '%s'\n", copy1);
        free(copy1);
    }

    // Case 2: strndup with n equal to string length
    char *copy2 = strndup(original, strlen(original));
    if (copy2) {
        printf("Copy2 (n=strlen): '%s'\n", copy2);
        free(copy2);
    }

    // Case 3: strndup with n greater than string length
    char *copy3 = strndup(original, 100);
    if (copy3) {
        printf("Copy3 (n=100): '%s'\n", copy3);
        free(copy3);
    }

    // Case 4: strndup with empty string
    char *copy4 = strndup("", 10);
    if (copy4) {
        printf("Copy4 (empty string, n=10): '%s'\n", copy4);
        free(copy4);
    }

    return 0;
}
