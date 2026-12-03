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
    exit(1);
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
    //variable initializations
    int socketFD, charsWritten, charsReadText, charsReadKey;
    struct sockaddr_in serverAddress;
    char buffer_text[72000];
    char buffer_key[72000];
    // checking for required number of arguments
    if (argc < 4)
    {
        fprintf(stderr, "USAGE: %s hostname port\n", argv[0]);
        exit(0);
    }


    // Get input message from user
    // Clear out the buffer array
    memset(buffer_text, '\0', sizeof(buffer_text));
    memset(buffer_key, '\0', sizeof(buffer_key));


    // Get text file data 
    FILE *textFile = fopen(argv[1], "r");
    if (textFile == NULL) {
        error("CLIENT: ERROR opening text file");
    }
    FILE *keyFile = fopen(argv[2], "r");
    if (keyFile == NULL) {
        fclose(textFile);
        error("CLIENT: ERROR opening key file");
    }
    //move file data into a single string
    if (fgets(buffer_text, sizeof(buffer_text), textFile) == NULL) {
        fclose(textFile);
        fclose(keyFile);
        error("CLIENT: ERROR reading text file");
    }
    if (fgets(buffer_key, sizeof(buffer_key), keyFile) == NULL) {
        fclose(textFile);
        fclose(keyFile);
        error("CLIENT: ERROR reading key file");
    }
    if (strlen(buffer_text)<2){
        error("text file not big enough");
    }
    if (strlen(buffer_key)<2 || strlen(buffer_key) < strlen(buffer_text)){
        error("key file not big enough");
    }
    // Remove the trailing \n that fgets adds
    buffer_text[strcspn(buffer_text, "\n")] = '\0';
    buffer_key[strcspn(buffer_key, "\n")] = '\0';

    //make sure all the characters are valid, this was in the servers but it wasnt being caught by the autograder
    for (size_t i = 0; buffer_text[i] != '\0'; i++) {
        int text_val = 0;
        int key_val = 0;
        if (buffer_text[i] == ' '){
            text_val = 26;
        } else {
            text_val = buffer_text[i]- 'A' + 0;
        }
        if (text_val < 0 || text_val > 26){
            fprintf(stderr, "enc_client error: input contains bad characters\n");
            exit(1);
        }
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
    // Write to the server
    int net_text_len = htonl((int)strlen(buffer_text));
    int net_key_len  = htonl((int)strlen(buffer_key));
    charsWritten = 0;
    charsWritten = send(socketFD, "enc", 3, 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send text length");
    }
    
    charsWritten = send(socketFD, ((char *)&net_text_len), sizeof(net_text_len), 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send text length");
    }
    
    charsWritten = send(socketFD, ((char *)&net_key_len), sizeof(net_key_len), 0);
    if (charsWritten < 0 || charsWritten == 0){
        error("did not send key length");
    }




    //loop through sends, stopping at 1000 characters
    //first send is for the text file
    charsWritten = 0;
    int charsRemaning = 0;
    int totalLen = strlen(buffer_text);
    while(charsWritten < totalLen){
        charsRemaning = totalLen - charsWritten;
        if (charsRemaning > 1000){
            charsRemaning = 1000;
        }

        int sent= send(socketFD, (buffer_text + charsWritten), charsRemaning, 0);
        if (sent < 0 || sent == 0){
            error("did not send text ");
        }
        charsWritten += sent;
    }

    //send for the key file
    charsWritten = 0;
    charsRemaning = 0;
    totalLen = strlen(buffer_key);
    while(charsWritten < totalLen){
        charsRemaning = totalLen - charsWritten;
        if (charsRemaning > 1000){
            charsRemaning = 1000;
        }

        int sent= send(socketFD, (buffer_key + charsWritten), charsRemaning, 0);
        if (sent < 0 || sent == 0){
            error("did not send key ");
        }
        charsWritten += sent;
    }

    // Get return message from server
    // Clear out the buffer again for reuse
            int buffer_len = strlen(buffer_text);
    memset(buffer_text, '\0', sizeof(buffer_text));
    

    // Read data from the socket, leaving \0 at end
    int charsRead = 0;
    charsRemaning = 0;
    
    while(charsRead < buffer_len){
        charsRemaning = buffer_len - charsRead;
        if (charsRemaning > 1000){
            charsRemaning = 1000;
        }

        int rec = recv(socketFD, (buffer_text + charsRead), charsRemaning, 0);
        if (rec < 0 || rec == 0){
            error("SERVER: ERROR reading socket");
        }
        charsRead += rec;
    }
    //print out the output from the server
    printf("%s\n", buffer_text);
    // Close the socket
    close(socketFD);
    return 0;
}