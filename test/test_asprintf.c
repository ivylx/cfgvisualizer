#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    char *buffer1 = NULL;
    char *buffer2 = NULL;
    char *buffer3 = NULL;

    int x = 42;
    const char *msg = "instrumentation test";

    // Simple string allocation
    asprintf(&buffer1, "Hello, world!");
    printf("Buffer1: %s\n", buffer1);

    // Formatted string with variables
    asprintf(&buffer2, "Value of x is %d and message is: %s", x, msg);
    printf("Buffer2: %s\n", buffer2);

    // Edge case: empty format string
    asprintf(&buffer3, "");
    printf("Buffer3 (should be empty): '%s'\n", buffer3);

    // Cleanup
    free(buffer1);
    free(buffer2);
    free(buffer3);

    return 0;
}
