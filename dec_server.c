#include "common.h"

int main(int argc, char *argv[]) {
    if ( argc != 2)
    {
        fprintf ( stderr, "Usage: dec_server listening_port\n");
        return 1;
    }
    // Start the decryption server
    return start_server( argv[1], "DEC1", "dec_server");
}
