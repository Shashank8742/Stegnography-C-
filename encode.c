#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Move file pointer to the end of the file
    fseek(fptr, 0, SEEK_END);

    // Get the current position, which is the file size
    uint size = ftell(fptr);

    // Move file pointer back to beginning
    rewind(fptr);

    // Return secret file size
    return size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // Step 1: Check whether source image has .bmp extension
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Source image must be a .bmp file\n");
        return e_failure;
    }

    // Store source image file name
    encInfo->src_image_fname = argv[2];


    // Step 2: Check whether secret file has an extension
    if (strrchr(argv[3], '.') == NULL)
    {
        printf("ERROR: Secret file must have an extension\n");
        return e_failure;
    }

    encInfo->secret_fname = argv[3];

    char *dot = strrchr(argv[3], '.');
    strcpy(encInfo->extn_secret_file, dot);


    // Step 3: Check whether stego image name is provided
    if (argv[4] != NULL)
    {
        // Check whether stego image has .bmp extension
        if (strstr(argv[4], ".bmp") == NULL)
        {
            printf("ERROR: Stego image must be a .bmp file\n");
            return e_failure;
        }

        // Store stego image file name
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        // Store default stego image name
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // Step 1: Get image capacity
    encInfo->image_capacity =
        get_image_size_for_bmp(encInfo->fptr_src_image);

    // Step 2: Get secret file size
    encInfo->size_secret_file =
        get_file_size(encInfo->fptr_secret);

    // Step 3: Check whether image has enough capacity
    if (encInfo->image_capacity >
        (16 + 32 + (strlen(encInfo->extn_secret_file) * 8) +
        32 + (encInfo->size_secret_file * 8)))
    {
        return e_success;
    }

    else
        return e_failure;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];

    rewind(fptr_src_image);

    if (fread(buffer, 54, 1, fptr_src_image) != 1)
    {
        printf("ERROR: Failed to read 54 bytes from source image\n");
        return e_failure;
    }

    printf("INFO: 54 bytes read successfully\n");

    if (fwrite(buffer, 54, 1, fptr_dest_image) != 1)
    {
        printf("ERROR: Failed to write 54 bytes to destination image\n");
        return e_failure;
    }

    printf("INFO: 54 bytes written successfully\n");

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];

    // Repeat for each character of magic string
    for (int i = 0; i < strlen(magic_string); i++)
    {
        // Step 1: Read 8 bytes from source file
        if (fread(buffer, 8, 1, encInfo->fptr_src_image) != 1)
        {
            return e_failure;
        }

        // Step 2: Encode one character into 8 image bytes
        if (encode_byte_to_lsb(magic_string[i], buffer) == e_failure)
        {
            return e_failure;
        }

        // Step 3: Write modified 8 bytes into destination file
        if (fwrite(buffer, 8, 1, encInfo->fptr_stego_image) != 1)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];

    // Step 1: Read 32 bytes from source image
    if (fread(buffer, 32, 1, encInfo->fptr_src_image) != 1)
    {
        return e_failure;
    }

    // Step 2: Encode the extension size into 32 bytes
    if (encode_size_to_lsb(size, buffer) == e_failure)
    {
        return e_failure;
    }

    // Step 3: Write modified 32 bytes to destination image
    if (fwrite(buffer, 32, 1, encInfo->fptr_stego_image) != 1)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8];

    // Repeat for each character of the extension
    for (int i = 0; i < strlen(file_extn); i++)
    {
        // Step 1: Read 8 bytes from source image
        if (fread(buffer, 8, 1, encInfo->fptr_src_image) != 1)
        {
            return e_failure;
        }

        // Step 2: Encode one character into 8 image bytes
        if (encode_byte_to_lsb(file_extn[i], buffer) == e_failure)
        {
            return e_failure;
        }

        // Step 3: Write modified bytes to destination image
        if (fwrite(buffer, 8, 1, encInfo->fptr_stego_image) != 1)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];

    // Step 1: Read 32 bytes from source image
    if (fread(buffer, 32, 1, encInfo->fptr_src_image) != 1)
    {
        return e_failure;
    }

    // Step 2: Encode file size into 32 image bytes
    if (encode_size_to_lsb(file_size, buffer) == e_failure)
    {
        return e_failure;
    }

    // Step 3: Write modified bytes to destination image
    if (fwrite(buffer, 32, 1, encInfo->fptr_stego_image) != 1)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[8];

    // Step 1: Read secret data from file
    fread(encInfo->secret_data, encInfo->size_secret_file, 1,
          encInfo->fptr_secret);

    // Step 2, 3 and 4: Encode each byte of secret data
    for (long i = 0; i < encInfo->size_secret_file; i++)
    {
        // Read 8 bytes from source image
        if (fread(buffer, 8, 1, encInfo->fptr_src_image) != 1)
        {
            return e_failure;
        }

        // Encode one secret byte into 8 image bytes
        if (encode_byte_to_lsb(encInfo->secret_data[i], buffer) == e_failure)
        {
            return e_failure;
        }

        // Write modified bytes to destination image
        if (fwrite(buffer, 8, 1, encInfo->fptr_stego_image) != 1)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1000];
    int bytes_remaining;

    while ((bytes_remaining = fread(buffer, 1, 1000, fptr_src)) > 0)
    {
        if (fwrite(buffer, 1, bytes_remaining, fptr_dest) != bytes_remaining)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)
    {
        // Clear the LSB of image byte
        image_buffer[i] = image_buffer[i] & 0xFE;

        // Get the bit from data and store it in image byte LSB
        image_buffer[i] = image_buffer[i] | ((data >> (7 - i)) & 1);
    }

    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for (int i = 0; i < 32; i++)
    {
        // Clear the LSB of image byte
        imageBuffer[i] = imageBuffer[i] & 0xFE;

        // Get one bit from size and store it in LSB
        imageBuffer[i] = imageBuffer[i] | ((size >> (31 - i)) & 1);
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    // Step 1: Open all required files
    if (open_files(encInfo) == e_failure)
    {
        printf("ERROR: Opening files failed\n");
        return e_failure;
    }

    printf("INFO: Opened all required files successfully\n");


    // Step 2: Check image capacity
    if (check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Insufficient image capacity\n");
        return e_failure;
    }

    printf("INFO: Image has enough capacity\n");


    // Step 3: Copy BMP header
    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Copying BMP header failed\n");
        return e_failure;
    }

    printf("INFO: BMP header copied successfully\n");


    // Step 4: Encode magic string
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        printf("ERROR: Encoding magic string failed\n");
        return e_failure;
    }

    printf("INFO: Magic string encoded successfully\n");


    // Step 5: Encode secret file extension size
    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),
                                      encInfo) == e_failure)
    {
        printf("ERROR: Encoding secret file extension size failed\n");
        return e_failure;
    }

    printf("INFO: Secret file extension size encoded successfully\n");


    // Step 6: Encode secret file extension
    if (encode_secret_file_extn(encInfo->extn_secret_file,
                                encInfo) == e_failure)
    {
        printf("ERROR: Encoding secret file extension failed\n");
        return e_failure;
    }

    printf("INFO: Secret file extension encoded successfully\n");


    // Step 7: Encode secret file size
    if (encode_secret_file_size(encInfo->size_secret_file,
                                encInfo) == e_failure)
    {
        printf("ERROR: Encoding secret file size failed\n");
        return e_failure;
    }

    printf("INFO: Secret file size encoded successfully\n");


    // Step 8: Encode secret file data
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("ERROR: Encoding secret file data failed\n");
        return e_failure;
    }

    printf("INFO: Secret file data encoded successfully\n");


    // Step 9: Copy remaining image data
    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Copying remaining image data failed\n");
        return e_failure;
    }

    printf("INFO: Remaining image data copied successfully\n");

    return e_success;
}