#include <errno.h>
#include <string.h>
#include <stdio.h>

#include<fcntl.h>
#include<unistd.h>
#include<dirent.h>
#include<sys/stat.h>
#include"platform/file.h"
#include"data_structures/buffer.h"
#include"core/memory_context.h"

Mint_File_Handle file_open(const char* path, File_Mode mode)
{
    u32 flag;
    switch(mode)
    {
        case FILE_READ:
            flag = O_RDONLY;
            break;
        case FILE_WRITE:
            flag = O_WRONLY | O_CREAT | O_TRUNC;
            break;
        case FILE_READ_WRITE:
            flag = O_RDWR | O_CREAT;
            break;
        case FILE_WRITE_APPEND:
            flag = O_WRONLY | O_CREAT | O_APPEND;
            break;
        default:
            return (Mint_File_Handle){ .handle = (u64)-1, .valid = false, .mode = mode };
    }

    // 0644 means Owner -> read/write, everyone else -> read
    int fd = open(path, flag, 0644);
    Mint_File_Handle handle = (Mint_File_Handle){
        .handle = (u64)(fd),
        .valid = true,
        .mode = mode
    };

    if (fd == -1)
    {
        handle.valid = false;
    }

    return handle;
}

void file_close(Mint_File_Handle* handle)
{
    if (handle == NULL || !handle->valid)
    {
        return;
    }

    close((int)(handle->handle));
    handle->handle = -1; // 2^64-1
    handle->valid = 0; 
}

u64 file_read(Mint_File_Handle handle, void* buffer, u64 size)
{
    if (!handle.valid || buffer == NULL)
    {
        return 0;
    }

    int fd = (int)(handle.handle);
    ssize_t bytes = read(fd, buffer, size);
    if (bytes < 0)
    {
        return 0;
    }

    return (u64)(bytes);
}

u64 file_write(Mint_File_Handle handle, const void* buffer, u64 size)
{
    if (!handle.valid || buffer == NULL)
    {
        return 0;
    }

    int fd = (int)(handle.handle);
    ssize_t bytes = write(fd, buffer, size);
    if (bytes < 0)
    {
        return 0;
    }
    return (u64)(bytes);
}

void file_truncate(Mint_File_Handle handle, u64 size)
{
    if (!handle.valid)
    {
        return;
    }

    int fd = (int)(handle.handle);
    if (ftruncate(fd, (off_t)size) != 0)
    {
        return;
    }
}


b8 file_seek(Mint_File_Handle handle, i64 offset, File_Seek_Mode mode)
{
    if (!handle.valid)
    {
        return false;
    }
    int whence;

    switch(mode)
    {
        case FILE_SEEK_END:
            whence = SEEK_END;
            break;
        case FILE_SEEK_BEGIN:
            whence = SEEK_SET;
            break;
        case FILE_SEEK_CURRENT:
            whence = SEEK_CUR;
            break;
        default:
            return false;
    }

    int fd = (int)(handle.handle);
    return lseek(fd, offset, whence) != -1;
}

u64 file_tell(Mint_File_Handle handle)
{
    if (!handle.valid)
    {
        return 0;
    }

    int fd = (int)(handle.handle);
    off_t result = lseek(fd, 0, SEEK_CUR);

    if (result == -1)
    {
        return 0;
    }
    return (u64)(result);
}

u64 file_size(Mint_File_Handle handle)
{
    if (!handle.valid)
    {
        return 0;
    }
    struct stat st;
    if (fstat((int)handle.handle, &st) != 0)
    {
        // noticing an incredibly weird bug with config reloads, where fstat returns 0 for no reason. Running from shell via GDB returns the proper value. Leaving this here so that I can run and get some output when it eventually fails and I come back to this issue.
        fprintf(stderr,
            "[FILE] fstat failed: fd=%d, errno=%d (%s)\n",
            (int)handle.handle, errno, strerror(errno));
        return 0;
    }

    return (u64)st.st_size;
}

b8 file_flush(Mint_File_Handle handle)
{
    if (!handle.valid)
    {
        return false;
    }

    int fd = (int)handle.handle;
    int result;

    do
    {
        result = fsync(fd);
    }
    while (result == -1 && errno == EINTR);

    return result == 0;
}

File_Info file_info(const char* path)
{
    File_Info info = {0};

    struct stat st;
    if (stat(path, &st) != 0)
    {
        return info;
    }

    info.exists = true;
    info.size = (u64)st.st_size;
    info.is_directory = S_ISDIR(st.st_mode);

    // Seconds since Unix epoch
 #ifdef __APPLE__
    info.last_write = (Mint_Time)st.st_mtimespec.tv_sec * 1000000000 +
                      (Mint_Time)st.st_mtimespec.tv_nsec;
#else
    info.last_write = (Mint_Time)st.st_mtim.tv_sec * 1000000000 +
                      (Mint_Time)st.st_mtim.tv_nsec;
#endif

    info.path = path;
    return info;
}


static void files_in_dir_internal(const char* path, b8 recursive, const char*** files)
{
    DIR* directory = opendir(path);

    if (!directory)
    {
        return;
    }

    struct dirent* entry;

    while ((entry = readdir(directory)) != NULL)
    {
        // Skip current and parent directory.
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        // Construct full path.
        u64 path_length = strlen(path);
        u64 name_length = strlen(entry->d_name);
        b8 needs_separator = path_length > 0 && path[path_length - 1] != '/';
        u64 full_length = path_length + needs_separator + name_length;
        char* full_path = (char*)(freelist_alloc(memory_context.persistent_heap, full_length + 1, alignof(char), MINT_ALLOCATION_NONE));
        memcpy(full_path, path, path_length);
        u64 offset = path_length;

        if (needs_separator)
        {
            full_path[offset++] = '/';
        }
        memcpy(full_path + offset, entry->d_name, name_length);
        full_path[full_length] = '\0';

        struct stat info;
        // lstat does not follow symbolic links.
        if (lstat(full_path, &info) != 0)
        {
            freelist_free(memory_context.persistent_heap, (u8*)full_path);
            continue;
        }

        if (S_ISDIR(info.st_mode))
        {
            if (recursive)
            {
                files_in_dir_internal(full_path, recursive, files);
            }
        }
        else if (S_ISREG(info.st_mode))
        {
            buffer_push(*files, full_path);
        }
        else
        {
            freelist_free(memory_context.persistent_heap, (u8*)full_path);
        }
    }

    closedir(directory);

}

const char** files_in_dir(const char* path, b8 recursive)
{
    const char** files;
    buffer_create(files, memory_context.persistent_heap);
    files_in_dir_internal(path, recursive, &files);
    return files;
}
