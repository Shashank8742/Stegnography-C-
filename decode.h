#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

/*
 * Structure to store information required for
 * decoding secret file from stego image.
 */

typedef struct _DecodeInfo
{
    /* Source Image info */
    char *src_image_fname;
    FILE *fptr_src_image;

    /* Secret File Info */
    char secret_fname[30];
    FILE *fptr_secret;

    char extn_secret_file[5];
    char secret_data[100];
    long size_secret_file;

} DecodeInfo;


/* Read and validate Decode arguments from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);


/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);


/* Get File pointers for input and output files */
Status open_dec_files(DecodeInfo *decInfo);


/* Decode Magic String */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);


/* Decode secret file extension size */
Status decode_secret_file_extn_size(int *size, DecodeInfo *decInfo);

/* Decode secret file extension */
Status decode_secret_file_extn(int size, DecodeInfo *decInfo);


/* Decode secret file size */
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo);


/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);


/* Decode a byte from LSB of image data */
Status decode_byte_to_lsb(char *image_buffer, char *data);


/* Decode a size from LSB of image data */
Status decode_size_to_lsb(char *imageBuffer, int *size);

#endif