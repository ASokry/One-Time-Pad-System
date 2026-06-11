# One-Time Pad System

## Description
This network-based cryptography system consists of five programs, where clients request background servers to securely encrypt or decrypt text files over local network sockets using a customized One-Time Pad (OTP) methodology. The OTP technique uses a randomly generated key—a string composed only of uppercase letters and spaces—to encrypt and decrypt the text files.

Example text files (`plaintext1`, `plaintext2`, and `plaintext3`) are provided for use with this system. Note: `plaintext3` contains invalid characters to test error handling and will not be encrypted.

**Constraints:**
* The system only encrypts/decrypts strings made up of uppercase letters and spaces.
* The key must be equal to or longer than the plaintext strings.

## Requirements
* A Linux distribution (e.g., Ubuntu)
* GCC (can be installed by running the following commands in the Linux shell):
    * `sudo apt-get update`
    * `sudo apt-get install gcc`

## Instructions
1. Open this directory in the shell.
2. Compile all programs by running: **`./compileall.sh`**
3. Run `enc_server` as a background server on a port number: **`./enc_server PORT_NUMBER_1 &`**
4. Run `dec_server` as a background server on a different port number: **`./dec_server PORT_NUMBER_2 &`**
5. Generate a key via `keygen`; specify a length and save to a file: **`./keygen 1024 > keyfile`**
6. Encrypt plaintext via the `enc_server` port and save to a file: **`./enc_client plaintext1 keyfile PORT_NUMBER_1 > ciphertext1`**
7. Decrypt ciphertext via the `dec_server` port: **`./dec_client ciphertext1 keyfile PORT_NUMBER_2`**
8. The decrypted text will be outputted to the shell.

## Example Command Steps
1. **`./compileall.sh`**
2. **`./enc_server 50001 &`**
3. **`./dec_server 50002 &`**
4. **`./keygen 1024 > keyfile`**
5. **`./enc_client plaintext1 keyfile 50001 > ciphertext1`**
6. **`./dec_client ciphertext1 keyfile 50002`**
