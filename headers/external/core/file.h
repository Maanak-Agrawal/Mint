#pragma once
#include"core/types.h"
#include"core/time.h"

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
    Mint_Time last_write;

    b8 exists;
    b8 is_directory;
} File_Info;

typedef enum {
    FILE_READ,
    FILE_WRITE,
    FILE_READ_WRITE,
    FILE_WRITE_APPEND
} File_Mode;

typedef enum {
    FILE_SEEK_END,
    FILE_SEEK_BEGIN,
    FILE_SEEK_CURRENT
} File_Seek_Mode;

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
 *  Moves file cursor
 */
b8 file_seek(Mint_File_Handle handle, i64 offset, File_Seek_Mode mode);

/*
 *  Returns the current file cursor position
 */
u64 file_tell(Mint_File_Handle handle);

/*
 *  Returns the size of the file while maintaining cursor position.
 */
u64 file_size(Mint_File_Handle handle);

/*
 *   Returns a fully populated File_Info struct with information from whatever is at path.
 */
File_Info file_info(const char* path);

