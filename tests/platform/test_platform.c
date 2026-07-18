#include"mint_test.h"
#include"platform/file.h"
#include"platform/virtual_memory.h"
#include"platform/time.h"
#include<string.h>

static void test_virtual_memory(void)
{
    u64 page = vm_page_size();
    ENGINE_ASSERT(page > 0, "vm_page_size");
    ENGINE_ASSERT(vm_granularity() > 0, "vm_granularity");

    VM_Block block = vm_reserve(page * 4);
    ENGINE_ASSERT(block.data != NULL && block.data != (void*)(i64)-1, "vm_reserve");
    ENGINE_ASSERT(block.size >= page * 4, "vm_reserve size");

    ENGINE_ASSERT(vm_commit(block.data, page) == true, "vm_commit");
    memset(block.data, 0xAB, page);
    ENGINE_ASSERT(((u8*)block.data)[0] == 0xAB, "committed write");

    ENGINE_ASSERT(vm_decommit(block.data, page) == true, "vm_decommit");
    vm_release(block.data, block.size);
}

static void test_file_io(void)
{
    mint_test_ensure_temp_dir();

    char path[256];
    mint_test_temp_path(path, sizeof(path), "platform_roundtrip.txt");

    const char* payload = "hello mint";
    u64 payload_len = strlen(payload);

    Mint_File_Handle w = file_open(path, FILE_WRITE);
    ENGINE_ASSERT(w.valid, "file_open write");
    ENGINE_ASSERT(file_write(w, payload, payload_len) == payload_len, "file_write");
    file_close(&w);
    ENGINE_ASSERT(w.valid == 0, "file_close invalidates");

    Mint_File_Handle r = file_open(path, FILE_READ);
    ENGINE_ASSERT(r.valid, "file_open read");
    ENGINE_ASSERT(file_size(r) == payload_len, "file_size");

    char buf[64] = {0};
    ENGINE_ASSERT(file_read(r, buf, payload_len) == payload_len, "file_read");
    ENGINE_ASSERT(memcmp(buf, payload, payload_len) == 0, "file_read contents");

    ENGINE_ASSERT(file_seek(r, 0, FILE_SEEK_BEGIN) == true, "file_seek begin");
    ENGINE_ASSERT(file_tell(r) == 0, "file_tell begin");

    file_close(&r);

    Mint_File_Handle rw = file_open(path, FILE_READ_WRITE);
    ENGINE_ASSERT(rw.valid, "file_open rw");
    file_truncate(rw, 5);
    ENGINE_ASSERT(file_size(rw) == 5, "file_truncate");
    file_close(&rw);

    File_Info info = file_info(path);
    ENGINE_ASSERT(info.exists == true, "file_info exists");
    ENGINE_ASSERT(info.is_directory == false, "file_info not dir");
    ENGINE_ASSERT(info.size == 5, "file_info size");
}

static void test_time(void)
{
    Mint_Time a = time_now();
    Mint_Time b = time_now();
    ENGINE_ASSERT(b >= a, "time_now monotonic non-decreasing");

    Mint_Time wall = time_now_wall();
    ENGINE_ASSERT(wall > 0, "time_now_wall");

    Mint_Time since = mint_now();
    ENGINE_ASSERT(since >= 0, "mint_now");

    ENGINE_ASSERT(time_to_s(1000000000ull) == 1.0, "time_to_s");
    ENGINE_ASSERT(time_to_ms(1000000000ull) == 1000.0, "time_to_ms");
    ENGINE_ASSERT(time_frequency() == 1000000000ull, "time_frequency");
    ENGINE_ASSERT(time_from_seconds(1.0) == 1000000000ull, "time_from_seconds");
    ENGINE_ASSERT(time_from_ms(1.0) == 1000000ull, "time_from_ms");

    Mint_Date_Time date = time_to_date(wall);
    ENGINE_ASSERT(date.year >= 2020, "time_to_date year");
    ENGINE_ASSERT(date.month >= 1 && date.month <= 12, "time_to_date month");
    ENGINE_ASSERT(date.day >= 1 && date.day <= 31, "time_to_date day");
}

int main(void)
{
    mint_test_boot();

    test_virtual_memory();
    test_file_io();
    test_time();

    ENGINE_INFO("test_platform: ok");
    mint_test_shutdown();
    return 0;
}
