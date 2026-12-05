#include "common.h"

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr,
                "Usage: dec_client ciphertext key port\n");
        return 1;
    }

    // Connect to the decryption server
    return start_client(argv[1], argv[2], argv[3],
                        "DEC1", "dec_server");
}
