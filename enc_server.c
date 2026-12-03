#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>


// Error function used for reporting issues
void error(const char *msg)
{
    perror(msg);
    exit(1);
}
// Set up the address struct for the server socket
void setupAddressStruct(struct sockaddr_in *address,
                        int portNumber)
{
    // Clear out the address struct
    memset((char *)address, '\0', sizeof(*address));
    // The address should be network capable
    address->sin_family = AF_INET;
    // Store the port number
    address->sin_port = htons(portNumber);
    // Allow a client at any address to connect to this server
    address->sin_addr.s_addr = INADDR_ANY;
}
int main(int argc, char *argv[])
{
    int connectionSocket, charsRead;
    char buffer[72000];
    struct sockaddr_in serverAddress, clientAddress;
    socklen_t sizeOfClientInfo = sizeof(clientAddress);
    // Check usage & args
    if (argc < 2)
    {
        fprintf(stderr, "USAGE: %s port\n", argv[0]);
        exit(1);
    }
    // Create the socket that will listen for connections
    int listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket < 0)
    {
        error("ERROR opening socket");
    }
    // Set up the address struct for the server socket
    setupAddressStruct(&serverAddress, atoi(argv[1]));
    // Associate the socket to the port
    if (bind(listenSocket,
             (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        error("ERROR on binding");
    }
    // Start listening for connetions. Allow up to 5 connections to queue up
    listen(listenSocket, 5);
    // Accept a connection, blocking if one is not available until one connects
    while (1)
    {








                connectionSocket = accept(listenSocket,
                                  (struct sockaddr *)&clientAddress,
                                  &sizeOfClientInfo);
                if (connectionSocket < 0)
                {
                    error("ERROR on accept");
                }






            int spawnpid = -5;
            fflush(stdout);
            // If fork is successful, the value of spawnpid will be 0 in the child and will be the child's pid in the parent
            spawnpid = fork();
            switch (spawnpid)//runs the switch for whether the one being run is a child or parent
            {
            case -1:
                //fail
                exit(1);
                break;
            case 0:
                //the child, runs the function

                // printf("SERVER: Connected to client running at host %d port %d\n",
                //        ntohs(clientAddress.sin_addr.s_addr),
                //        ntohs(clientAddress.sin_port));
                // Get the message from the client and display it
                memset(buffer, '\0', sizeof(buffer));
                int net_text_len = 0, net_key_len = 0;

                char client_code[4] = {0};
                int n = recv(connectionSocket, client_code, 3, 0);
                if (n <= 0) {
                    fprintf(stderr, "SERVER: ERROR reading client handshake\n");
                    close(connectionSocket);
                    exit(1);
                }
                if (n < 3 || strncmp(client_code, "enc", 3) != 0) {
                    fprintf(stderr, "SERVER: Rejected non-encryption client connection\n");
                    close(connectionSocket);
                    exit(1);
                }

                n = recv(connectionSocket, &net_text_len, sizeof(net_text_len), 0);
                if (n <= 0) {
                    perror("SERVER: ERROR reading text length");
                    
                }
                int text_len = ntohl(net_text_len);

                n = recv(connectionSocket, &net_key_len, sizeof(net_key_len), 0);
                if (n <= 0) {
                    error("SERVER: ERROR reading key length");
                }
                int key_len = ntohl(net_key_len);

                char *recv_text = calloc(text_len + 1, 1);
                char *recv_key = calloc(key_len + 1, 1);
                if (!recv_text || !recv_key) {
                    error("SERVER: ERROR allocating memory");
                }




                charsRead = 0;
                int charsRemaning = 0;
                while(charsRead < text_len){
                    charsRemaning = text_len - charsRead;
                    if (charsRemaning > 1000){
                        charsRemaning = 1000;
                    }

                    int rec = recv(connectionSocket, (recv_text + charsRead), charsRemaning, 0);
                    if (rec < 0 || rec == 0){
                        error("SERVER: ERROR reading text");
                    }
                    charsRead += rec;
                }
                charsRead = 0;
                charsRemaning = 0;
                while(charsRead < key_len){
                    charsRemaning = key_len - charsRead;
                    if (charsRemaning > 1000){
                        charsRemaning = 1000;
                    }

                    int rec = recv(connectionSocket, (recv_key + charsRead), charsRemaning, 0);
                    if (rec < 0 || rec == 0){
                        error("SERVER: ERROR reading text");
                    }
                    charsRead += rec;
                }



                for (size_t i = 0; recv_text[i] != '\0'; i++) {
                    int text_val = 0;
                    int key_val = 0;
                    if (recv_text[i] == ' '){
                        text_val = 26;
                    } else {
                        text_val = recv_text[i]- 'A' + 0;
                    }
                    if (text_val < 0 || text_val > 26){
                        fprintf(stderr, "SERVER: invalid character in input\n");
                        free(recv_text);
                        free(recv_key);
                        close(connectionSocket);
                        exit(1);
                    }
                    if (recv_key[i] == ' '){
                        key_val = 26;
                    } else {
                        key_val = recv_key[i]- 'A' + 0;
                    }
                    int buffer_val = text_val + key_val;
                    
                    if (buffer_val > 26){
                        buffer_val = buffer_val - 27;
                    }
                    if (buffer_val > 26){
                        buffer_val = buffer_val - 27;
                    }
                    if (buffer_val == 26){
                        buffer[i] = ' ';
                    } else {
                        buffer[i] = 'A' + buffer_val;
                    }

                }
                // spawnpid is 0 in the child

                // Only reached if execvp fails:
                int charsWritten = 0;
                charsRemaning = 0;
                int totalLen =  strlen(buffer);
                while(charsWritten < totalLen){
                    charsRemaning = totalLen - charsWritten;
                    if (charsRemaning > 1000){
                        charsRemaning = 1000;
                    }

                    int sent= send(connectionSocket, (buffer + charsWritten), charsRemaning, 0);
                    if (sent < 0 || sent == 0){
                        error("ERROR SERVER : send to socket ");
                    }
                    charsWritten += sent;
                }
                free(recv_text);
                free(recv_key);
                close(connectionSocket);
                exit(1);
            default:
                //parent manages the child
                
                int childStatus = 0;
                // if (curr_command->is_bg && !foreground_only)
                // {
                //     printf("background pid is %d\n", spawnpid);
                //     fflush(stdout);
                // }
                // else
                // {
                //     waitpid(spawnpid, &childStatus, 0);
                //     // Update foreground exit / signal status here
                // }

                if (WIFEXITED(childStatus))
                {
                    // Normal exit (e.g., exit(0), exit(1), or returning from main)
                    int code = WEXITSTATUS(childStatus);

                }
                else if (WIFSIGNALED(childStatus))
                {
                    // Terminated by an unhandled signal (e.g., SIGTERM, SIGKILL)x
                    int sig = WTERMSIG(childStatus);

                }
                fflush(stdout);
                break;


            }










        
        




        // Send a Success message back to the client




        // Close the connection socket for this client
        
    }
    // Close the listening socket
    close(listenSocket);
    return 0;
}