#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Global Variables
const char* KEY_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";

// Functions
void processNum(char* input, int* num);
void generateKey(char* str, int length);

// Program Name: keygen.c
// Author: Anthony Sokry
// This program will create a random key of capital letters and blank spaces.
int main (int argc, char **argv){
    // Check args
    if (argc < 2)
    {
        fprintf(stderr, "Argument was not provided! Please input a whole number greater than 0.\n");
        fprintf(stderr, "Example: ./keygen 32\n");
        return EXIT_FAILURE;
    }
    srand(time(NULL));

    // Get key length
    int keyLength; 
    processNum(argv[1], &keyLength);

    // Generate the key
    char* key = malloc((keyLength + 2) * sizeof(char)); // includes space for '\n' and '\0'
    generateKey(key, keyLength);
    printf("%s", key); // outputs directly to stdout
    
    free(key);
    return EXIT_SUCCESS;
}

// Function to save inputted key length integer if valid
// Arguments: one int pointer: num, one string: input
// Return: None
void processNum(char* input, int* num){
    *num = atoi(input);

    if(*num < 1) {
        fprintf(stderr, "Input is not a valid whole number or is too large.\n");
        fprintf(stderr, "Please input a whole number greater than 0.\n");
        exit(EXIT_FAILURE);
    }
}

// Function to generate key using random capitol letters and blank spaces
// Arguments: one int: length, one string: str
// Return: None
void generateKey(char* str, int length){
    int index = 0;
    int charsetLength = strlen(KEY_CHARS);
    while(index < length){
        // Get random number between 0 to 26
        str[index] = KEY_CHARS[rand() % charsetLength];
        index++;
    }
    str[index] = '\n'; // add '\n'
    str[index + 1] = '\0'; // add '\0'
}