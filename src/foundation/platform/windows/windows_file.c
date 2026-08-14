#include"platform/file.h"
#include<windows.h>
#define WINDOWS_TO_UNIX_EPOCH 116444736000000000ULL

static HANDLE mint_to_handle(Mint_File_Handle handle)
{
    return (HANDLE)(uintptr_t)handle.handle;
}

static Mint_File_Handle make_handle(HANDLE handle, File_Mode mode)
{
    Mint_File_Handle result = {0};

    if (handle == INVALID_HANDLE_VALUE)
    {
        result.handle = (u64)-1;
        result.valid = 0;
        result.mode = mode;
        return result;
    }

    result.handle = (u64)(uintptr_t)handle;
    result.valid = 1;
    result.mode = mode;

    return result;
}

Mint_File_Handle file_open(const char* path, File_Mode mode)
{
    DWORD access = 0;
    DWORD creation = 0;

    switch (mode)
    {
        case FILE_READ:
            access = GENERIC_READ;
            creation = OPEN_EXISTING;
            break;

        case FILE_WRITE:
            access = GENERIC_WRITE;
            creation = CREATE_ALWAYS;
            break;

        case FILE_READ_WRITE:
            access = GENERIC_READ | GENERIC_WRITE;
            creation = OPEN_ALWAYS;
            break;

        case FILE_WRITE_APPEND:
            access = FILE_APPEND_DATA;
            creation = OPEN_ALWAYS;
            break;

        default:
            return make_handle(INVALID_HANDLE_VALUE, mode);
    }

    HANDLE handle = CreateFileA(
        path,
        access,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        creation,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (handle != INVALID_HANDLE_VALUE && mode == FILE_WRITE_APPEND)
    {
        SetFilePointer(handle, 0, NULL, FILE_END);
    }

    return make_handle(handle, mode);
}

void file_close(Mint_File_Handle* handle)
{
    if (!handle || !handle->valid)
    {
        return;
    }

    CloseHandle(mint_to_handle(*handle));

    handle->valid = 0;
    handle->handle = (u64)-1;
}

u64 file_read(Mint_File_Handle handle, void* buffer, u64 size)
{
    if (!handle.valid || !buffer)
    {
        return 0;
    }
    DWORD read = 0;

    if (!ReadFile(mint_to_handle(handle), buffer, (DWORD)size, &read, NULL))
    {
        return 0;
    }

    return read;
}

u64 file_write(Mint_File_Handle handle, const void* buffer, u64 size)
{
    if (!handle.valid || !buffer)
    {
        return 0;
    }
    DWORD written = 0;

    if (!WriteFile(mint_to_handle(handle), buffer, (DWORD)size, &written, NULL))
    {
        return 0;
    }

    return written;
}

b8 file_seek(Mint_File_Handle handle, i64 offset, File_Seek_Mode mode)
{
    if (!handle.valid)
    {
        return false;
    }
    DWORD origin;

    switch(mode)
    {
        case FILE_SEEK_BEGIN:
            origin = FILE_BEGIN;
            break;

        case FILE_SEEK_CURRENT:
            origin = FILE_CURRENT;
            break;

        case FILE_SEEK_END:
            origin = FILE_END;
            break;

        default:
            return false;
    }
    LARGE_INTEGER move;
    move.QuadPart = offset;

    return SetFilePointerEx(mint_to_handle(handle), move, NULL, origin);
}

u64 file_tell(Mint_File_Handle handle)
{
    if (!handle.valid)
    {
        return 0;
    }
    LARGE_INTEGER zero = {0};
    LARGE_INTEGER pos;

    if (!SetFilePointerEx( mint_to_handle(handle), zero, &pos, FILE_CURRENT))
    {
        return 0;
    }

    return (u64)pos.QuadPart;
}

u64 file_size(Mint_File_Handle handle)
{
    if (!handle.valid)
    {
        return 0;
    }
    LARGE_INTEGER size;

    if (!GetFileSizeEx(mint_to_handle(handle), &size))
    {
        return 0;
    }

    return (u64)size.QuadPart;
}

void file_truncate(Mint_File_Handle handle, u64 size)
{
    if (!handle.valid)
    {
        return;
    }
    LARGE_INTEGER pos;
    pos.QuadPart = size;

    if (!SetFilePointerEx(mint_to_handle(handle), pos, NULL, FILE_BEGIN))
    {
        return;
    }

    SetEndOfFile(mint_to_handle(handle));
}

File_Info file_info(const char* path)
{
    File_Info info = {0};
    WIN32_FILE_ATTRIBUTE_DATA data;

    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &data))
    {
        return info;
    }
    info.exists = true;

    info.is_directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

    ULARGE_INTEGER size;
    size.HighPart = data.nFileSizeHigh;
    size.LowPart = data.nFileSizeLow;

    info.size = size.QuadPart;

    ULARGE_INTEGER time;
    time.HighPart = data.ftLastWriteTime.dwHighDateTime;
    time.LowPart = data.ftLastWriteTime.dwLowDateTime;

    info.last_write = (Mint_Time)((time.QuadPart - WINDOWS_TO_UNIX_EPOCH) * 100);

    info.path = path;
    return info;
}
