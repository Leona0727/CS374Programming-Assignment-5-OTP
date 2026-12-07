#include "common.h"

int main( int argc, char *argv[])
{
    if ( argc != 2)
    {
        fprintf (stderr, "Usage: enc_server listening_port\n");
        return 1;
    }

    // Start the encryption server
    return start_server(argv[1], "ENC1", "enc_server");
}
