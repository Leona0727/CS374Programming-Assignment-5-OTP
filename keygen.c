#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <limits.h>

int main(int argc, char *argv[]) {
    // Check the command line arguments
    if  (argc != 2){
        fprintf (stderr, "Usage: keygen keylength\n");
        return 1;
    }

    // Convert the argument into an integer
    char  *end;
    errno = 0;
    long length = strtol ( argv[1], &end, 10);

    if (errno != 0 || *end != '\0' || length <= 0 || length > INT_MAX) {
        fprintf(stderr, "Error: invalid key length\n");
        return 1;
    }

    // Characters allowed in this assignment
    char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";

    // Start the random number generator
    srand(time(NULL));

    // Generate the key
    for (long i = 0; i < length; i++) {
        int randomNum = rand() % 27;
        printf ("%c", letters[randomNum]);
    }

    // Add a newline at the end
    printf ("\n");

    return 0;
}
