#pragma once
#include"core/types.h"
#include"platform/time.h"

/*
 *  Open mode for file_open().
 *  FILE_WRITE truncates; FILE_WRITE_APPEND appends.
 *  Create modes use permission 0644 (owner RW, others R) when a new file is made.
 */
typedef enum {
    FILE_READ,
    FILE_WRITE,
    FILE_READ_WRITE,
    FILE_WRITE_APPEND
} File_Mode;

/*
 *  Cursor origin for file_seek().
 */
typedef enum {
    FILE_SEEK_BEGIN,
    FILE_SEEK_CURRENT,
    FILE_SEEK_END
} File_Seek_Mode;

/*
 *  OS file descriptor wrapper.
 *  valid == false means the handle must not be used for I/O (failed open or closed).
 *  On failed open, handle may still hold an invalid OS id (e.g. (u64)-1).
 *  mode echoes the File_Mode passed to file_open().
 */
typedef struct {
    u64 handle;
    u8 valid;
    File_Mode mode;
} Mint_File_Handle;

/*
 *  Path metadata from file_info().
 *  last_write is wall-clock Mint_Time (ns since Unix epoch / file mtime).
 *  On failure (missing path, etc.) all fields are zero / false.
 */
typedef struct
{
    u64 size;
    Mint_Time last_write;
    b8 exists;
    b8 is_directory;
    const char* path;
} File_Info;

/*
 *  Opens path with the given mode.
 *  Created files use 0644 (owner RW, others R). Parent directories are not created.
 *  On failure or invalid mode: valid == false (handle may be (u64)-1).
 */
Mint_File_Handle file_open(const char* path, File_Mode mode);

/*
 *  Closes the OS file and invalidates *handle (valid = 0, handle = (u64)-1).
 *  No-op if handle is NULL or already invalid. Close errors are not reported.
 */
void file_close(Mint_File_Handle* handle);

/*
 *  Reads up to size bytes into buffer.
 *  Returns bytes read (may be < size). Returns 0 on invalid handle, NULL buffer,
 *  error, or EOF — callers cannot distinguish these cases.
 */
u64 file_read(Mint_File_Handle handle, void* buffer, u64 size);

/*
 *  Writes up to size bytes from buffer.
 *  Returns bytes written. Returns 0 on invalid handle, NULL buffer, or error.
 */
u64 file_write(Mint_File_Handle handle, const void* buffer, u64 size);

/*
 *  Sets the file length to size bytes.
 *  If size is less than the current length, data past size is discarded.
 *  If size is greater, the file is extended (new bytes are zero-filled).
 *  Does not move the file cursor — seek after shrinking if the cursor may
 *  have been past the new end.
 *  No-op if handle invalid or truncate fails (failure not reported).
 */
void file_truncate(Mint_File_Handle handle, u64 size);

/*
 *  Moves the file cursor relative to mode (begin / current / end).
 *  Returns true on success; false if handle invalid, mode invalid, or seek fails.
 */
b8 file_seek(Mint_File_Handle handle, i64 offset, File_Seek_Mode mode);

/*
 *  Returns the current file cursor position in bytes from the start.
 *  Returns 0 if handle invalid or query fails (ambiguous vs a real offset of 0).
 */
u64 file_tell(Mint_File_Handle handle);

/*
 *  Returns the file byte length.
 *  Returns 0 if handle invalid or any OS errors
 */
u64 file_size(Mint_File_Handle handle);

/*
 *  Flushes buffered file data to the underlying soorage device
 *  Returns flush success (true=succes, false = ivalid handle || OS error)
 */
b8 file_flush(Mint_File_Handle handle);

/*
 *  Stat metadata for path (size, mtime as wall Mint_Time, exists, is_directory).
 *  Returns a zeroed File_Info if the path cannot be stated.
 */
File_Info file_info(const char* path);

/*
 *  Enumerates regular files within a directory.
 *
 *  Requires Mint initialization up until memory context.
 *      Call `mint_memory_context_init()` before using.
 *      ** Will crash unless this is done **
 *
 *  Returns:
 *      A dynamically allocated array of `const char*` containing the
 *      paths of all discovered regular files.
 *
 *      Returned paths include the supplied directory path.
 *      Enumeration order is unspecified.
 *
 *  Limitations:
 *      - Symbolic links are ignored and never followed.
 *      - Special filesystem entries (sockets, pipes, devices, etc.) are ignored.
 *      - Inaccessible directories and entries are silently skipped.
 *      - Filesystem changes during enumeration may result in missing entries.
 *      - No maximum recursion depth is enforced.
 *      - No sorting is performed.
 *
 *  Memory:
 *      Uses `memory_context.persistent_heap` for all allocations.
 *      ** Array memory needs to be cleaned up. **
 *
 *      To do so:
 *      ```
 *      for (u64 i = 0; i < buffer_length(files); i++)
 *      {
 *          freelist_free(memory_context.persistent_heap, (u8*)(files[i]));
 *      }
 *      buffer_destroy(files);
 *      ```
 *
 *      The caller is responsible for freeing every returned path
 *      individually before destroying the array.
 */
const char** files_in_dir(const char* path, b8 recursive);
