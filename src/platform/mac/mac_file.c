#include<fcntl.h>
#include<unistd.h>
#include<sys/stat.h>
#include"core/file.h"

Mint_File_Handle file_open(const char* path, File_Mode mode)
{
    u32 flag;
    switch(mode)
    {
        case READ:
            flag = O_RDONLY;
            break;
        case WRITE:
            flag = O_WRONLY | O_CREAT | O_TRUNC;
            break;
        case READ_WRITE:
            flag = O_RDWR | O_CREAT;
            break;
        case WRITE_APPEND:
            flag = O_WRONLY | O_CREAT | O_APPEND;
            break;
    }

    // 0644 means Owner -> read/write, everyone else -> read
    int fd = open(path, flag, 0644);
    Mint_File_Handle handle = (Mint_File_Handle){
        .handle = (u64)(fd),
        .valid = true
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

void file_truncate(Mint_File_Handle handle)
{
    if (!handle.valid)
    {
        return;
    }

    int fd = (int)(handle.handle);
    ftruncate(fd, 0);
}
