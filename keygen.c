#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {

    if (argc != 2) {
        fprintf(stderr, "Usage: keygen keylength\n");
        return 1;
    }

    int length = atoi(argv[1]);

    if (length <= 0) {
        fprintf(stderr, "Error: invalid key length\n");
        return 1;
    }

    char characters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";

    srand(time(NULL));

    for (int i = 0; i < length; i++) {
        int random = rand() % 27;
        printf("%c", characters[random]);
    }

    printf("\n");

    return 0;
}
