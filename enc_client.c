#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>  // ssize_t
#include <sys/socket.h> // send(),recv()
#include <netdb.h>      // gethostbyname()
/**
 * Client code
 * 1. Create a socket and connect to the server specified in the command arugments.
 * 2. Prompt the user for input and send that input as a message to the server.
 * 3. Print the message received from the server and exit the program.
 */
// Error function used for reporting issues
void error(const char *msg)
{
    perror(msg);
    exit(0);
}
// Set up the address struct
void setupAddressStruct(struct sockaddr_in *address,
                        int portNumber,
                        char *hostname)
{
    // Clear out the address struct
    memset((char *)address, '\0', sizeof(*address));
    // The address should be network capable
    address->sin_family = AF_INET;
    // Store the port number
    address->sin_port = htons(portNumber);
    // Get the DNS entry for this host name
    struct hostent *hostInfo = gethostbyname(hostname);
    if (hostInfo == NULL)
    {
        fprintf(stderr, "CLIENT: ERROR, no such host\n");
        exit(0);
    }
    // Copy the first IP address from the DNS entry to sin_addr.s_addr
    memcpy((char *)&address->sin_addr.s_addr,
           hostInfo->h_addr_list[0],
           hostInfo->h_length);
}
int main(int argc, char *argv[])
{
    int socketFD, charsWritten, charsReadText, charsReadKey;
    struct sockaddr_in serverAddress;
    char buffer_text[256];
    char buffer_key[256];
    // Check usage & args
    if (argc < 4)
    {
        fprintf(stderr, "USAGE: %s hostname port\n", argv[0]);
        exit(0);
    }
    // Create a socket
    socketFD = socket(AF_INET, SOCK_STREAM, 0);
    if (socketFD < 0)
    {
        error("CLIENT: ERROR opening socket");
    }
    // Set up the server address struct
    setupAddressStruct(&serverAddress, atoi(argv[3]), "localhost");
    // Connect to server
    if (connect(socketFD, (struct sockaddr *)&serverAddress, sizeof(serverAddress)) <
        0)
    {
        error("CLIENT: ERROR connecting");
    }
    // Get input message from user
    printf("CLIENT: Enter text to send to the server, and then hit enter: ");
    // Clear out the buffer array
    memset(buffer_text, '\0', sizeof(buffer_text));
    memset(buffer_key, '\0', sizeof(buffer_key));
    // Get input from the user, trunc to buffer - 1 chars, leaving \0
    fgets(buffer_text, sizeof(buffer_text) - 1, stdin);
    fgets(buffer_key, sizeof(buffer_key) - 1, stdin);
    // Remove the trailing \n that fgets adds
    buffer_text[strcspn(buffer_text, "\n")] = '\0';
    buffer_key[strcspn(buffer_key, "\n")] = '\0';
    // Send message to server
    // Write to the server
    uint32_t net_text_len = htonl((uint32_t)strlen(buffer_text));
    uint32_t net_key_len  = htonl((uint32_t)strlen(buffer_key));
    charsWritten = 0;
    charsWritten = send(socketFD, ((char *)&net_text_len) + charsWritten, sizeof(strlen(buffer_text)) - charsWritten, 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send text length");
    }
    charsWritten = 0;
    charsWritten = send(socketFD, ((char *)&net_key_len) + charsWritten + charsWritten, sizeof(strlen(buffer_key)) - charsWritten, 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send key length");
    }
    charsWritten = 0;
    charsWritten = send(socketFD, (buffer_text) + charsWritten, strlen(buffer_key) - charsWritten, 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send text ");
    }
    charsWritten = 0;
    charsWritten = send(socketFD, (buffer_key) + charsWritten, strlen(buffer_key) - charsWritten, 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send key");
    }

    // Get return message from server
    // Clear out the buffer again for reuse
    memset(buffer_text, '\0', sizeof(buffer_text));
    memset(buffer_key, '\0', sizeof(buffer_text));
    // Read data from the socket, leaving \0 at end
    charsReadText = recv(socketFD, buffer_text, sizeof(buffer_text) - 1, 0);
    charsReadKey = recv(socketFD, buffer_key, sizeof(buffer_key) - 1, 0);
    if (charsReadText < 0)
    {
        error("CLIENT: ERROR reading from socket");
    }
    if (charsReadKey < 0)
    {
        error("CLIENT: ERROR reading from socket");
    }
    printf("CLIENT: I received this from the server: \"%s\"\n", buffer_text);
    // Close the socket
    close(socketFD);
    return 0;
}