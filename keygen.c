#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[])
{
    // Check if the user entered the key length
    if (argc != 2)
    {
        fprintf(stderr, "Usage: keygen keylength\n");
        return 1;
    }

    // Get the length from the command line
    int length = atoi(argv[1]);

    if (length <= 0)
    {
        fprintf(stderr, "Error: invalid key length\n");
        return 1;
    }

    // These are the 27 characters allowed in the assignment
    char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";

    // Start the random number generator
    srand(time(NULL));

    // Generate the random key
    for (int i = 0; i < length; i++)
    {
        int randomNum = rand() % 27;

        printf("%c", letters[randomNum]);
    }

    // Print a newline at the end
    printf("\n");

    return 0;
}
