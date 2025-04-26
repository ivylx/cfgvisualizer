#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    char **string_list = NULL;
    size_t count = 0;
    size_t capacity = 2;

    // Allocate initial array with calloc
    string_list = (char **)calloc(capacity, sizeof(char *));
    if (!string_list) {
        perror("calloc");
        return 1;
    }

    printf("Enter strings (type 'done' to finish):\n");

    while ((read = getline(&line, &len, stdin)) != -1) {
        // Remove newline
        if (line[read - 1] == '\n') {
            line[--read] = '\0';
        }

        if (strcmp(line, "done") == 0) {
            break;
        }

        // Resize array if needed using realloc
        if (count == capacity) {
            capacity *= 2;
            char **temp = realloc(string_list, capacity * sizeof(char *));
            if (!temp) {
                perror("realloc");
                break;
            }
            string_list = temp;
        }

        // Duplicate input using strdup
        string_list[count++] = strdup(line);
    }

    printf("\nYou entered:\n");
    for (size_t i = 0; i < count; ++i) {
        char *summary = NULL;

        // Use strndup to copy only first 5 characters
        char *short_copy = strndup(string_list[i], 5);

        // Use asprintf to format string
        asprintf(&summary, "Full: %s | Short: %s", string_list[i], short_copy);
        printf("%s\n", summary);

        free(short_copy);
        free(summary);
    }

    // Cleanup
    for (size_t i = 0; i < count; ++i) {
        free(string_list[i]);
    }
    free(string_list);
    free(line);

    return 0;
}