#include <stdio.h>
#include <stdlib.h>

int main()
{
    const int size = 100;
    int* p[size];
    int i;

    printf("allocate memory...\n");
    for(i = 0; i < size; i++)
    {
        p[i] = (int*)malloc(sizeof(int));
    }

    /* further processing */

    printf("deallocate memory...\n");
    for(i = 0; i < size; i++)
    {
        free(p[i]);
    }
    return 0;
}