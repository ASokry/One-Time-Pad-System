#include <arpa/inet.h>
#include <ctype.h>
#include <netdb.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

// Global variables
char* CLIENT_ID = "enc_client";

// Functions
bool isValidString(char* string);
bool isValidKeyLength(char* message, char* key);
int sendMessage(int socket, char* message);
int sendCompleteMessage(int socket, char* message, int totalBytes);
int receiveMessage(int socket, char** buffer, int* bufferSize);

// Function for reporting issues
// Arguments: one string: msg, one int: exitNum
// Return: None
void error(const char* msg, const int exitNum) { 
    perror(msg); 
    exit(exitNum); 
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
    // Assign localhost address
    address->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
}

// Program Name: enc_client.c
// Author: Anthony Sokry
// This program will connect to enc_server and asks it to perform a one-time pad style encryption using a key.
int main(int argc, char *argv[]) {
    // Check usage & args
    if (argc < 4) { 
        fprintf(stderr,"USAGE: %s hostname port\n", argv[0]); 
        exit(1); 
    }

    // Get message from file
    char* buffer = NULL; 
    size_t bufferSize = 0;
    FILE* file = fopen(argv[1], "r");
    if (file == NULL) error("CLIENT: Failed to open message file", 1);
    if (getline(&buffer, &bufferSize, file) == -1) {
        fclose(file);
        error("CLIENT: Failed to read message file", 1);
    }
    fclose(file);
    buffer[strcspn(buffer, "\n")] = '\0';

    // Get key from file
    char* key = NULL; 
    size_t keySize = 0;
    file = fopen(argv[2], "r");
    if (file == NULL) error("CLIENT: Failed to open key file", 1);
    if (getline(&key, &keySize, file) == -1) {
        fclose(file);
        error("CLIENT: Failed to read key file", 1);
    }
    fclose(file);
    key[strcspn(key, "\n")] = '\0';

    // Check if message and key is valid
    if(!isValidString(buffer) || !isValidString(key)) {
        free(buffer); free(key);
        fprintf(stderr, "enc_client error: input contains bad characters\n");
        exit(1);
    }

    // Check if key is valid length
    if(!isValidKeyLength(buffer, key)){
        free(buffer); free(key);
        error("CLIENT: Key is too short", 1);
    }
    
    // Create a socket
    int socketFD;
    struct sockaddr_in serverAddress;
    socketFD = socket(AF_INET, SOCK_STREAM, 0); 
    if (socketFD < 0) {
        free(key); free(buffer);
        error("CLIENT: ERROR opening socket", 0);
    }

    // Set up the server address struct
    setupAddressStruct(&serverAddress, atoi(argv[3]));

    // Connect to server
    if (connect(socketFD, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0){
        close(socketFD); free(key); free(buffer);
        error("CLIENT: ERROR connecting", 2);
    }

    // Send client id to server
    if(sendMessage(socketFD, CLIENT_ID) < 0) {
        close(socketFD); free(key); free(buffer);
        error("CLIENT: ERROR invalid connection", 1);
    }

    // Check id response from server
    int statusSize = 4;
    char* status = calloc(statusSize, sizeof(char));
    receiveMessage(socketFD, &status, &statusSize);
    if(status[0] == 'X') {
        close(socketFD); free(key); free(buffer);
        error("CLIENT: could not contact enc_server", 2);
    }
    free(status);

    // Send actual message to server
    if(sendMessage(socketFD, buffer) < 0) {
        close(socketFD); free(key); free(buffer);
        error("CLIENT: ERROR sending message", 1);
    }

    // Send the key to server
    if(sendMessage(socketFD, key) < 0 ) {
        close(socketFD); free(key); free(buffer);
        error("CLIENT: ERROR sending key", 1);
    }

    // Get return message from server
    int totalMsgChars = strlen(buffer);
    if (receiveMessage(socketFD, &buffer, &totalMsgChars) < 0) {
        close(socketFD); free(key); free(buffer);
        error("CLIENT: ERROR reading from socket", 0);
    }
    fprintf(stdout, "%s\n", buffer);

    // Close the socket
    close(socketFD);
    free(key);
    free(buffer);
    return 0;
}

// Function to validate message string
// Arguments: one string: string
// Return: true if the message is valid, otherwise false
bool isValidString(char* string) {
    int index = 0;
    while(index < strlen(string)){
        char c = string[index];
        index++;
        if(c == ' ' || c == '\n') continue;
        if(!isalpha(c)) return false;
        if(islower(c)) return false;
    }
    return true;
}

// Function to validate key string length
// Arguments: two strings: message, key
// Return: true if the key is of valid length, otherwise false
bool isValidKeyLength(char* message, char* key) {
    if(strlen(key) < strlen(message)) return false;
    return true;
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

        totalSent += charsWritten; // move pointer
        bytesLeft -= charsWritten; // update amount left to send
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