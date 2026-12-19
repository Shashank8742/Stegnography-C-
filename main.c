#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *);

int main(int argc, char *argv[]) // .aout -e <source_file> <secret_data_file> <optional>
{
    // Check whether the operation is encode or decode
    OperationType operation = check_operation_type(argv[1]);

    // If operation is encode
    if (operation == e_encode)
    {
        EncodeInfo encInfo;

        // Validate encode arguments
        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("ERROR: Read and validate encode arguments failed\n");
            return 1;
        }

        printf("Read and validate encode arguments successful\n");

        // Perform encoding
        if (do_encoding(&encInfo) == e_failure)
        {
            printf("ERROR: Encoding failed\n");
            return 1;
        }

        printf("Encoding successful\n");
    }

    else if (operation == e_decode)
    {
        DecodeInfo decInfo;

        // Validate encode arguments
        if (read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("ERROR: Read and validate encode arguments failed\n");
            return 1;
        }

        printf("Read and validate encode arguments successful\n");

        // Perform encoding
        if (do_decoding(&decInfo) == e_failure)
        {
            printf("ERROR: Encoding failed\n");
            return 1;
        }

        printf("Decoding successful\n");
    }

    else
    {
        printf("ERROR: Unsupported operation\n");
        return 1;
    }

    return 0;
}

OperationType check_operation_type(char *symbol)
{
    // Check symbol is -e or not
    if (symbol != NULL && symbol[0] == '-' && symbol[1] == 'e' && symbol[2] == '\0')
    {
        return e_encode;
    }

    // Check symbol is -d or not
    if (symbol != NULL && symbol[0] == '-' && symbol[1] == 'd' && symbol[2] == '\0')
    {
        return e_decode;
    }

    // Unsupported operation
    return e_unsupported;
}
