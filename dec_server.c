#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// Macros
#define MAX_CONNECTIONS 5

// Global Variables
const char* VALID_CLIENT_ID = "dec_client";
pid_t pidArr[MAX_CONNECTIONS] = {0};
int numOfPids = 0;

// Functions
int sendMessage(int socket, char* message);
int sendCompleteMessage(int socket, char* message, int totalBytes);
int receiveMessage(int socket, char** buffer, int* bufferSize);
void decrypt(char* message, char* key);
void checkChildProcesses();
void addChildProcess(pid_t value);

// Function for reporting issues
// Arguments: one string: msg
// Return: None
void error(const char *msg) {
    perror(msg);
    exit(1);
}

// Function to set up the address struct
// Arguments: one struct sockaddr_in pointer: address, one int: portNumber
// Return: None
void setupAddressStruct(struct sockaddr_in* address, int portNumber){
    // Clear out the address struct
    memset((char*) address, '\0', sizeof(*address)); 
    // The address should be network capable
    address->sin_family = AF_INET;
    // Store the port number
    address->sin_port = htons(portNumber);
    // Allow a client at the localhost address to connect to this server
    address->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
}

// Program Name: dec_server.c
// Author: Anthony Sokry
// This program will decrypt ciphertext for dec_client. Must run in the background as a daemon.
int main (int argc, char *argv[]){
    // Check usage & args
    if (argc < 2) { 
        fprintf(stderr,"USAGE: %s port\n", argv[0]); 
        exit(1);
    }

    // Storage variables
    int clientSize = 256;
    char* client = calloc(clientSize, sizeof(char));
    int bufferSize = 256;
    char* buffer = calloc(bufferSize, sizeof(char));
    int keySize = 256;
    char* key = calloc(keySize, sizeof(char));

    // Create socket that will listen for connections
    int listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket < 0) {
        free(key); free(buffer); free(client);
        error("SERVER: ERROR opening socket");
    }

    // Set up the address struct
    struct sockaddr_in serverAddress, clientAddress;
    setupAddressStruct(&serverAddress, atoi(argv[1]));

    // Allow reuse of local port number
    int yes = 1;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));

    // Associate the socket to the port
    if (bind(listenSocket, (struct sockaddr *)&serverAddress, sizeof(serverAddress)) < 0){
        close(listenSocket); free(key); free(buffer); free(client);
        error("SERVER: ERROR on binding");
    }

    // Listen for connetions, up to 5 connections
    listen(listenSocket, MAX_CONNECTIONS);

    // Accept a connection, blocking if one is not available until one connects
    socklen_t sizeOfClientInfo = sizeof(clientAddress);
    while(1){
        checkChildProcesses();

        // Accept connection request and create a connection socket
        int connectionSocket = accept(listenSocket, (struct sockaddr *)&clientAddress, &sizeOfClientInfo);
        if (connectionSocket < 0) {
            perror("SERVER: ERROR on accept");
            continue;
        }

        // Allow only five concurrent socket connections
        if(numOfPids >= MAX_CONNECTIONS) {
            close(connectionSocket);
            perror("SERVER: Server is full");
            continue;
        }

        // Start child process
        pid_t childPid = fork();
        if(childPid == -1) {
            close(connectionSocket);
            perror("SERVER: ERROR on fork");
            continue;
        } else if(childPid == 0) {
            close(listenSocket); // no longer need to listen
            printf("SERVER: Connected to client at host %d port %d\n", ntohs(clientAddress.sin_addr.s_addr), ntohs(clientAddress.sin_port));
            
            // Receive client's id
            if(receiveMessage(connectionSocket, &client, &clientSize) < 0) {
                close(connectionSocket);
                free(key); free(buffer); free(client);
                perror("SERVER: ERROR receiving id");
                _exit(1);
            }

            // Check if id is valid
            if(strcmp(client, VALID_CLIENT_ID) != 0) {
                char denied[2] = "X";
                sendMessage(connectionSocket, denied); // send denied response
                close(connectionSocket);
                free(key); free(buffer); free(client);
                perror("SERVER: Invalid connection");
                _exit(1);
            }
            char approved[2] = "O";
            sendMessage(connectionSocket, approved);

            // Receive actual message from client
            if(receiveMessage(connectionSocket, &buffer, &bufferSize) < 0) {
                close(connectionSocket);
                free(key); free(buffer); free(client);
                perror("SERVER: ERROR receiving message");
                _exit(1);
            }

            // Receive key from client
            if(receiveMessage(connectionSocket, &key, &keySize) < 0) {
                close(connectionSocket);
                free(key); free(buffer); free(client);
                perror("SERVER: ERROR receiving key");
                _exit(1);
            }

            //Decrypt the message
            decrypt(buffer, key);

            // Send a message back to the client
            if (sendMessage(connectionSocket, buffer) < 0){
                close(connectionSocket);
                free(key); free(buffer); free(client);
                perror("SERVER: ERROR writing to socket");
                _exit(1);
            }

            // End child process
            close(connectionSocket);
            free(key); free(buffer); free(client);
            _exit(0);
        } else {
            addChildProcess(childPid);
            close(connectionSocket);
        }
    }

    // End program
    close(listenSocket);
    free(key); free(buffer); free(client);
    return 0;
}

// Function to send message length and actual string to recipient of connected socket
// Arguments: one int: socket, one string: message
// Return: 0 if message was sent successfully, otherwise -1
int sendMessage(int socket, char* message) {
    int messageSize = strlen(message);
    uint32_t messageLen = htonl(messageSize);

    // Send length of string
    if (sendCompleteMessage(socket, (char*)&messageLen, sizeof(messageLen)) < 0) {
        return -1;
    }

    // Send actual string
    if (sendCompleteMessage(socket, message, messageSize) < 0) {
        return -1;
    }
    return 0;
}

// Function to send message in its entirety to recipient of connected socket
// Arguments: two int: socket and totalBytes, one string: message
// Return: 0 if message was sent successfully, otherwise -1
int sendCompleteMessage(int socket, char* message, int totalBytes) {
    int totalSent = 0;
    int bytesLeft = totalBytes;
    int charsWritten;

    // Send string in its entirety
    while (totalSent < totalBytes) {
        charsWritten = send(socket, message + totalSent, bytesLeft, 0);
        
        if (charsWritten < 0) return -1;

        totalSent += charsWritten;
        bytesLeft -= charsWritten;
    }
    return 0;
}

// Function to receive message from sender of connected socket
// Arguments: one int: socket, one string pointer: buffer, one int pointer: bufferSize
// Return: 0 if message was received successfully, otherwise -1
int receiveMessage(int socket, char** buffer, int* bufferSize) {
    uint32_t network_len;
    
    // Get the message length
    if (recv(socket, &network_len, sizeof(network_len), MSG_WAITALL) <= 0) return -1;
    uint32_t msg_len = ntohl(network_len); // Convert back to host byte order

    // Resize buffer if needed
    if(msg_len + 1 > *bufferSize) {
        *bufferSize = msg_len + 1;
        char* tempBuffer = realloc(*buffer, (*bufferSize) * sizeof(char));
        *buffer = tempBuffer;
    }

    // Get actual message
    if (recv(socket, *buffer, msg_len, MSG_WAITALL) <= 0) return -1;
    (*buffer)[msg_len] = '\0'; // Null-terminate the string safely
    return 0;
}

// Function to decrypt message from sender of connected socket
// Arguments: two string: message, key
// Return: None
void decrypt(char* message, char* key){
    int index = 0;
    while(message[index] != '\0'){
        // Convert message char to int
        int msgCipher;
        if (message[index] == ' ') msgCipher = 26;
        else msgCipher = message[index] - 'A';

        // Convert key char to int
        int keyCipher;
        if (key[index] == ' ') keyCipher = 26;
        else keyCipher = key[index] - 'A';

        // Get mod char
        int decode = (msgCipher - keyCipher);
        if (decode < 0) decode += 27;
        decode = decode % 27;
        char decodeText;
        if (decode == 26) decodeText = ' ';
        else decodeText = decode + 'A';

        message[index] = decodeText;
        index++;
    }
}

// Function to maintain number of active child processes
// Arguments: None
// Return: None
void checkChildProcesses(){
    for(int i = 0; i < MAX_CONNECTIONS; i++){
        if (pidArr[i] <= 0) continue;

        pid_t result = waitpid(pidArr[i], NULL, WNOHANG);

        // If child process ended, free the slot
        if (result > 0) {
            pidArr[i] = 0;
            numOfPids--;
        }
    }
}

// Function to add active child process to array
// Arguments: one pid_t: value
// Return: None
void addChildProcess(pid_t value){
    for(int i = 0; i < MAX_CONNECTIONS; i++){
        if (pidArr[i] == 0) {
            pidArr[i] = value;
            numOfPids++;
            break;
        }
    }
}