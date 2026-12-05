#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <limits.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>

#define MAX_DATA 10000000

// Send all data, even if send() sends only part of it
static int send_all(int socketFD, const void *buffer, size_t length)
{
    const char *data = buffer;
    size_t total = 0;

    while (total < length)
    {
        ssize_t n = send(socketFD, data + total, length - total, 0);

        if (n <= 0)
        {
            return 0;
        }

        total += n;
    }

    return 1;
}

// Receive all data
static int recv_all(int socketFD, void *buffer, size_t length)
{
    char *data = buffer;
    size_t total = 0;

    while (total < length)
    {
        ssize_t n = recv(socketFD, data + total, length - total, 0);

        if (n <= 0)
        {
            return 0;
        }

        total += n;
    }

    return 1;
}

// Read a file and remove its ending newline
static char *read_text_file(const char *filename, size_t *length)
{
    FILE *file = fopen(filename, "r");

    if (file == NULL)
    {
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return NULL;
    }

    long fileSize = ftell(file);

    if (fileSize < 0 || fileSize > MAX_DATA + 2)
    {
        fclose(file);
        return NULL;
    }

    rewind(file);

    char *buffer = malloc((size_t)fileSize + 1);

    if (buffer == NULL)
    {
        fclose(file);
        return NULL;
    }

    size_t count = fread(buffer, 1, (size_t)fileSize, file);

    if (count != (size_t)fileSize || ferror(file))
    {
        free(buffer);
        fclose(file);
        return NULL;
    }

    fclose(file);

    // Remove the newline at the end
    if (count > 0 && buffer[count - 1] == '\n')
    {
        count--;
    }

    // Remove carriage return if the file uses CRLF
    if (count > 0 && buffer[count - 1] == '\r')
    {
        count--;
    }

    buffer[count] = '\0';
    *length = count;

    return buffer;
}

// Check if all characters are allowed
static int valid_text(const char *text, size_t length)
{
    for (size_t i = 0; i < length; i++)
    {
        if (!((text[i] >= 'A' && text[i] <= 'Z') ||
              text[i] == ' '))
        {
            return 0;
        }
    }

    return 1;
}

// Convert a character into a number
static int char_value(char c)
{
    if (c == ' ')
    {
        return 26;
    }

    return c - 'A';
}

// Convert a number back into a character
static char value_char(int value)
{
    if (value == 26)
    {
        return ' ';
    }

    return 'A' + value;
}

// Encrypt or decrypt the message
static void process_text(char *message, const char *key,
                         size_t length, int decrypt)
{
    for (size_t i = 0; i < length; i++)
    {
        int messageValue = char_value(message[i]);
        int keyValue = char_value(key[i]);

        int result;

        if (decrypt)
        {
            result = (messageValue - keyValue + 27) % 27;
        }
        else
        {
            result = (messageValue + keyValue) % 27;
        }

        message[i] = value_char(result);
    }
}

// Check the port number
static int get_port(const char *text)
{
    char *end;
    errno = 0;

    long port = strtol(text, &end, 10);

    if (errno != 0 || *end != '\0' ||
        port < 1 || port > 65535)
    {
        return -1;
    }

    return (int)port;
}

// Run the server
static int start_server(const char *portText,
                        const char *mode,
                        const char *programName)
{
    int port = get_port(portText);

    if (port == -1)
    {
        fprintf(stderr, "%s: invalid port\n", programName);
        return 1;
    }

    // Create the server socket
    int listenFD = socket(AF_INET, SOCK_STREAM, 0);

    if (listenFD < 0)
    {
        perror("socket");
        return 1;
    }

    int yes = 1;

    setsockopt(listenFD, SOL_SOCKET, SO_REUSEADDR,
               &yes, sizeof(yes));

    struct sockaddr_in serverAddress;

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind the socket to the port
    if (bind(listenFD, (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("bind");
        close(listenFD);
        return 1;
    }

    // Wait for client connections
    if (listen(listenFD, 5) < 0)
    {
        perror("listen");
        close(listenFD);
        return 1;
    }

    int activeChildren = 0;

    while (1)
    {
        // Remove finished child processes
        while (waitpid(-1, NULL, WNOHANG) > 0)
        {
            activeChildren--;
        }

        struct sockaddr_in clientAddress;
        socklen_t clientLength = sizeof(clientAddress);

        int clientFD = accept(listenFD,
                              (struct sockaddr *)&clientAddress,
                              &clientLength);

        if (clientFD < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("accept");
            continue;
        }

        // Allow up to five clients at once
        while (activeChildren >= 5)
        {
            if (waitpid(-1, NULL, 0) > 0)
            {
                activeChildren--;
            }
            else if (errno != EINTR)
            {
                break;
            }
        }

        pid_t childPID = fork();

        if (childPID < 0)
        {
            perror("fork");
            close(clientFD);
            continue;
        }

        if (childPID == 0)
        {
            // Child process handles this client
            close(listenFD);

            char request[4];

            if (!recv_all(clientFD, request, 4))
            {
                close(clientFD);
                _exit(1);
            }

            // Make sure the client is using the correct server
            if (memcmp(request, mode, 4) != 0)
            {
                char reject = 'N';
                send_all(clientFD, &reject, 1);
                close(clientFD);
                _exit(1);
            }

            char acceptMessage = 'Y';

            if (!send_all(clientFD, &acceptMessage, 1))
            {
                close(clientFD);
                _exit(1);
            }

            uint32_t sizes[2];

            if (!recv_all(clientFD, sizes, sizeof(sizes)))
            {
                close(clientFD);
                _exit(1);
            }

            size_t messageLength = ntohl(sizes[0]);
            size_t keyLength = ntohl(sizes[1]);

            if (messageLength > MAX_DATA ||
                keyLength > MAX_DATA ||
                keyLength < messageLength)
            {
                fprintf(stderr, "%s: invalid input lengths\n",
                        programName);
                close(clientFD);
                _exit(1);
            }

            char *message = malloc(messageLength + 1);
            char *key = malloc(keyLength + 1);

            if (message == NULL || key == NULL)
            {
                fprintf(stderr, "%s: memory allocation failed\n",
                        programName);
                free(message);
                free(key);
                close(clientFD);
                _exit(1);
            }

            // Receive the message and key
            if (!recv_all(clientFD, message, messageLength) ||
                !recv_all(clientFD, key, keyLength))
            {
                free(message);
                free(key);
                close(clientFD);
                _exit(1);
            }

            if (!valid_text(message, messageLength) ||
                !valid_text(key, keyLength))
            {
                fprintf(stderr, "%s: bad characters received\n",
                        programName);

                free(message);
                free(key);
                close(clientFD);
                _exit(1);
            }

            message[messageLength] = '\0';

            // Process the message
            int decrypt = (strcmp(mode, "DEC1") == 0);

            process_text(message, key, messageLength, decrypt);

            // Send the result back
            send_all(clientFD, message, messageLength);

            free(message);
            free(key);

            close(clientFD);
            _exit(0);
        }
        else
        {
            // Parent continues accepting new clients
            close(clientFD);
            activeChildren++;
        }
    }

    close(listenFD);
    return 0;
}

// Run the client
static int start_client(const char *messageFile,
                        const char *keyFile,
                        const char *portText,
                        const char *mode,
                        const char *programName)
{
    size_t messageLength;
    size_t keyLength;

    // Read the input files
    char *message = read_text_file(messageFile, &messageLength);

    if (message == NULL)
    {
        fprintf(stderr, "%s: could not read %s\n",
                programName, messageFile);
        return 1;
    }

    char *key = read_text_file(keyFile, &keyLength);

    if (key == NULL)
    {
        fprintf(stderr, "%s: could not read %s\n",
                programName, keyFile);
        free(message);
        return 1;
    }

    // Check for invalid characters
    if (!valid_text(message, messageLength) ||
        !valid_text(key, keyLength))
    {
        fprintf(stderr, "%s error: input contains bad characters\n",
                programName);

        free(message);
        free(key);
        return 1;
    }

    // Check the key length
    if (keyLength < messageLength)
    {
        fprintf(stderr, "Error: key '%s' is too short\n", keyFile);

        free(message);
        free(key);
        return 1;
    }

    int port = get_port(portText);

    if (port == -1)
    {
        fprintf(stderr, "%s: invalid port\n", programName);
        free(message);
        free(key);
        return 1;
    }

    // Create a client socket
    int socketFD = socket(AF_INET, SOCK_STREAM, 0);

    if (socketFD < 0)
    {
        perror("socket");
        free(message);
        free(key);
        return 2;
    }

    struct sockaddr_in serverAddress;

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1",
              &serverAddress.sin_addr);

    // Connect to the server
    if (connect(socketFD, (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        fprintf(stderr,
                "Error: could not contact %s on port %d\n",
                programName, port);

        close(socketFD);
        free(message);
        free(key);
        return 2;
    }

    // Identify which server we want to use
    if (!send_all(socketFD, mode, 4))
    {
        fprintf(stderr, "Error: server communication failed\n");
        close(socketFD);
        free(message);
        free(key);
        return 2;
    }

    char response;

    if (!recv_all(socketFD, &response, 1) || response != 'Y')
    {
        fprintf(stderr,
                "Error: could not contact %s on port %d\n",
                programName, port);

        close(socketFD);
        free(message);
        free(key);
        return 2;
    }

    // Send the message and key lengths
    uint32_t sizes[2];

    sizes[0] = htonl((uint32_t)messageLength);
    sizes[1] = htonl((uint32_t)keyLength);

    int success = send_all(socketFD, sizes, sizeof(sizes));

    // Send the actual message and key
    if (success)
    {
        success = send_all(socketFD, message, messageLength);
    }

    if (success)
    {
        success = send_all(socketFD, key, keyLength);
    }

    // Receive the result
    char *result = malloc(messageLength + 1);

    if (result == NULL)
    {
        success = 0;
    }

    if (success)
    {
        success = recv_all(socketFD, result, messageLength);
    }

    if (!success)
    {
        fprintf(stderr, "%s: communication failed\n", programName);
    }
    else
    {
        // Print the result with a newline
        fwrite(result, 1, messageLength, stdout);
        printf("\n");
    }

    free(result);
    free(message);
    free(key);
    close(socketFD);

    return success ? 0 : 1;
}

#endif
