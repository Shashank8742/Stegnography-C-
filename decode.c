#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "decode.h"
#include "types.h"
#include "common.h"


Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Step 1: Check source image
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Source image should be .bmp\n");
        return e_failure;
    }

    decInfo->src_image_fname = argv[2];

    // Step 2: Check output filename
    if (argv[3] != NULL)
    {
        // User has given output filename
        strcpy(decInfo->secret_fname, argv[3]);
    }
    else
    {
        // Output filename will be created later
        // using source image name + decoded extension

        strcpy(decInfo->secret_fname, argv[2]);

        // Remove ".bmp"
        char *dot = strstr(decInfo->secret_fname, ".bmp");

        if (dot != NULL)
        {
            *dot = '\0';
        }
    }

    return e_success;
}

Status open_dec_files(DecodeInfo *decInfo)
{
    decInfo->fptr_src_image =
        fopen(decInfo->src_image_fname, "rb");

    if (decInfo->fptr_src_image == NULL)
    {
        printf("ERROR: Unable to open source image\n");
        return e_failure;
    }

    // Skip 54-byte BMP header
    fseek(decInfo->fptr_src_image, 54, SEEK_SET);

    printf("INFO: Source image opened successfully\n");

    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char buffer[8];
    char decoded_data;
    char user_magic_string[20];

    // Ask user to enter the passkey
    printf("Enter the passkey: ");
    scanf(" %[^\n]", user_magic_string);

    // Decode magic string from stego image
    for (int i = 0; i < strlen(magic_string); i++)
    {
        // Read 8 bytes from stego image
        if (fread(buffer, 8, 1, decInfo->fptr_src_image) != 1)
        {
            return e_failure;
        }

        // Decode one character
        if (decode_byte_to_lsb(buffer, &decoded_data) == e_failure)
        {
            return e_failure;
        }

        // Compare user input with decoded magic string
        if (user_magic_string[i] != decoded_data)
        {
            return e_failure;
        }
    }

    // Make sure user didn't enter extra characters
    if (user_magic_string[strlen(magic_string)] != '\0')
    {
        return e_failure;
    }

    printf("Passkey matched successfully\n");

    return e_success;
}

Status decode_secret_file_extn_size(int *size, DecodeInfo *decInfo)
{
    char buffer[32];

    // Read 32 bytes from stego image
    if (fread(buffer, 32, 1, decInfo->fptr_src_image) != 1)
    {
        return e_failure;
    }

    // Decode 32 bits and store the result in size
    if (decode_size_to_lsb(buffer, size) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}

Status decode_secret_file_extn(int size, DecodeInfo *decInfo)
{
    char buffer[8];
    char data;

    for (int i = 0; i < size; i++)
    {
        // Read 8 bytes from stego image
        if (fread(buffer, 8, 1, decInfo->fptr_src_image) != 1)
        {
            return e_failure;
        }

        // Decode one character
        if (decode_byte_to_lsb(buffer, &data) == e_failure)
        {
            return e_failure;
        }

        decInfo->extn_secret_file[i] = data;
    }

    decInfo->extn_secret_file[size] = '\0';

    return e_success;
}

Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo)
{
    char buffer[32];
    int size;

    // Read 32 bytes from stego image
    if (fread(buffer, 32, 1, decInfo->fptr_src_image) != 1)
    {
        return e_failure;
    }

    // Decode the size
    if (decode_size_to_lsb(buffer, &size) == e_failure)
    {
        return e_failure;
    }

    // Store decoded size
    *file_size = size;

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char data;

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        // Read 8 bytes from stego image
        if (fread(buffer, 8, 1, decInfo->fptr_src_image) != 1)
        {
            return e_failure;
        }

        // Decode one byte from 8 image bytes
        if (decode_byte_to_lsb(buffer, &data) == e_failure)
        {
            return e_failure;
        }

        // Write decoded byte into secret file
        if (fwrite(&data, 1, 1, decInfo->fptr_secret) != 1)
        {
            return e_failure;
        }
    }

    return e_success;
}


Status decode_byte_to_lsb(char *image_buffer, char *data)
{
    *data = 0;

    for (int i = 0; i < 8; i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 1);
    }

    return e_success;
}

Status decode_size_to_lsb(char *imageBuffer, int *size)
{
    *size = 0;

    for (int i = 0; i < 32; i++)
    {
        *size = (*size << 1) | (imageBuffer[i] & 1);
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    int extn_size;

    // Step 1: Open source image
    if (open_dec_files(decInfo) == e_failure)
    {
        printf("ERROR: Opening files failed\n");
        return e_failure;
    }
    printf("INFO: Files opened successfully\n");


    // Step 2: Decode and verify magic string
    if (decode_magic_string(MAGIC_STRING, decInfo) == e_failure)
    {
        printf("ERROR: Wrong passkey\n");
        return e_failure;
    }
    printf("INFO: Passkey matched successfully\n");


    // Step 3: Decode secret file extension size
    if (decode_secret_file_extn_size(&extn_size, decInfo) == e_failure)
    {
        printf("ERROR: Decoding secret file extension size failed\n");
        return e_failure;
    }
    printf("INFO: Secret file extension size decoded successfully\n");


    // Step 4: Decode secret file extension
    if (decode_secret_file_extn(extn_size, decInfo) == e_failure)
    {
        printf("ERROR: Decoding secret file extension failed\n");
        return e_failure;
    }
    printf("INFO: Secret file extension decoded successfully\n");


    // Step 5: Add decoded extension to output filename
    strcat(decInfo->secret_fname, decInfo->extn_secret_file);


    // Step 6: Open secret file
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "w");

    if (decInfo->fptr_secret == NULL)
    {
        printf("ERROR: Unable to create secret file\n");
        return e_failure;
    }

    printf("INFO: Secret file created successfully\n");


    // Step 7: Decode secret file size
    if (decode_secret_file_size(&decInfo->size_secret_file, decInfo) == e_failure)
    {
        printf("ERROR: Decoding secret file size failed\n");
        return e_failure;
    }
    printf("INFO: Secret file size decoded successfully\n");


    // Step 8: Decode secret file data
    if (decode_secret_file_data(decInfo) == e_failure)
    {
        printf("ERROR: Decoding secret file data failed\n");
        return e_failure;
    }
    printf("INFO: Secret file data decoded successfully\n");


    return e_success;
}