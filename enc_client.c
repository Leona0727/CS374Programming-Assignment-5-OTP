#include "common.h"

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr,
                "Usage: enc_client plaintext key port\n");
        return 1;
    }

    // Connect to the encryption server
    return start_client(argv[1], argv[2], argv[3],
                        "ENC1", "enc_server");
}
