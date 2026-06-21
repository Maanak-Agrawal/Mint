#pragma once
#include"core/types.h"

/*
 *  This is here to lessen dependency on stdio
 *      1) A void* to the appropriate OS file handle
 *      2) A u64 representing the OS file handle
 * 
*/
typedef struct {
    u64 handle;
    u8 valid;
} Mint_File_Handle;

typedef struct
{
    u64 size;
    // In absolute time
    u64 last_write;

    b8 exists;
    b8 is_directory;
} File_Info;

typedef enum {
    READ,
    WRITE,
    READ_WRITE,
    WRITE_APPEND
} File_Mode;

/*
 *  Files created this way will be:
 *      Owner: Read/Write
 *      Others: Read
 */
Mint_File_Handle file_open(const char* path, File_Mode mode);

/*
 *  Invalidates the handle after closing it.
 */
void file_close(Mint_File_Handle* handle);

/*
 *  Reads size bytes into the passed in buffer
 *  Returns the number of bytes read
 */
u64 file_read(Mint_File_Handle handle, void* buffer, u64 size);

/*
 *  Writes the bytes contained in buffer into the file
 *  Returns the number of bytes written
 */
u64 file_write(Mint_File_Handle handle, const void* buffer, u64 size);

/*
 *  Deletes all of the contents of the file.
 */
void file_truncate(Mint_File_Handle handle);

/*
 *  This cannot currently be written due to the lack of time platform.
 */
File_Info file_info(const char* path);

