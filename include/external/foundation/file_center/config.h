#pragma once
#include"core/types.h"
#include"data_structures/string.h"
#include"platform/file.h"
#include"allocators/generic_allocator.h"

/*
 *  JSON config primitive (yyjson). Same frame as Image / Shader / Mesh
 *  (source + dirty + payload). Caller supplies Generic_Allocator for the Config
 *  object and read buffer; the yyjson doc tree uses libc malloc (alc=NULL).
 *
 *      Generic_Allocator heap = { ... freelist adapters ... };
 *      Config_Code code;
 *      Config* config = config_load(source, &heap, &code);
 *      if (code != CONFIG_OK) { ... }
 *      config_destroy(config);
 *
 *  code must be non-NULL; if NULL, load/parse log FILE_CENTER_ERROR and return NULL.
 *  Root JSON value must be an object. Top-level keys only — nested objects/arrays
 *  are invisible to getters. No write-back API (dirty is unused for persistence).
 */

typedef enum
{
    CONFIG_OK = 0,
    CONFIG_ERROR_INVALID_INPUT,
    CONFIG_ERROR_PARSE,
    CONFIG_ERROR_READ,
    CONFIG_ERROR_MEMORY,
} Config_Code;

typedef struct
{
    Mint_File_Handle source; /* by value; authoritative open may live in FC resources */
    b8 dirty;                /* reserved; always false after successful load/parse */
    void* handle;            /* yyjson_doc*; opaque to callers */
    Generic_Allocator allocator;
} Config;

/* --- load / parse -------------------------------------------------------- */

/*
 *  Parse UTF-8 bytes into a new Config allocated from allocator.
 *  length 0 means strlen(bytes) when bytes is a C string.
 *  source is left invalid. Sets dirty = false on success.
 */
Config* config_parse(const void* bytes, u64 length, Generic_Allocator* allocator, Config_Code* code);

/*
 *  Seek source to begin, read into a temporary buffer from allocator, parse,
 *  return a new Config. Does not close source. Stores source on the Config.
 */
Config* config_load(Mint_File_Handle source, Generic_Allocator* allocator, Config_Code* code);

/*
 *  Free yyjson doc and the Config object via the stored allocator. Safe on NULL.
 *  Does not close source.
 */
void config_destroy(Config* config);

/* --- getters ------------------------------------------------------------- */

/*
 *  Top-level object keys only. Missing / wrong-type → false / 0 / empty view
 *  (indistinguishable from real false/0). String views live until config_destroy.
 */
b8 config_get_bool(const Config* config, const char* key);
i64 config_get_i64(const Config* config, const char* key);
u64 config_get_u64(const Config* config, const char* key);
u32 config_get_u32(const Config* config, const char* key);
f32 config_get_f32(const Config* config, const char* key);
String_View config_get_string(const Config* config, const char* key);
