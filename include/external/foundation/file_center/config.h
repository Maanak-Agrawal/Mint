#pragma once
#include"core/types.h"
#include"data_structures/array.h"
#include"data_structures/string.h"
#include"platform/file.h"
#include"allocators/generic_allocator.h"
#include"math/vec2.h"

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
 *  code must be non-NULL; if NULL, load/parse log FILE_CENTER_ASSERT and crash.
 *  Root JSON value must be an object. Top-level keys only — nested objects
 *  are invisible to getters. Top-level string arrays are readable via
 *  config_get_string_array. No write-back API (dirty is unused for persistence).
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
    b8 dirty;                /* true after successful config_reload / hotswap; consumers clear */
    void* handle;            /* yyjson_doc*; opaque to callers */
    void* root;              /* yyjson_val*; object represented by this Config */
    b8 owns_document;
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
void config_destroy(Config* config, b8 retain_pointer, b8 retain_resources);

/*
 *  Re-read `source` and replace the yyjson doc on an existing Config (same pointer).
 *  Sets dirty = true on success. Does not close source. false on failure (Config unchanged).
 */
b8 config_reload(Config* config, Mint_File_Handle source);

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

/*
 *  Top-level keys as String_View elements in a new Array (Array_Value) on
 *  memory_context.persistent_heap. Views point into the yyjson doc (valid until
 *  config_destroy). Caller owns the Array — array_destroy when done.
 *  NULL config / no root object → NULL. Empty object → empty Array (length 0).
 */
Array* config_get_keys(const Config* config);

/*
 *  Top-level string array at `key` as String_View elements in a new Array
 *  (Array_Value) on memory_context.persistent_heap. Views point into the yyjson
 *  doc (valid until config_destroy). Caller owns the Array — array_destroy when
 *  done. Missing key / not an array / NULL config → NULL. Empty array → empty
 *  Array (length 0). Non-string elements are skipped.
 */
Array* config_get_string_array(const Config* config, const char* key);

Array* config_get_float_array(const Config* config, const char* key);
Vec2 config_get_vec2(const Config* config, const char* key);

/*
 *  Retrieve a nested JSON object as a new Config view.
 *  The returned Config shares the parent's yyjson document.
 *  Does not own the document; caller owns the Config wrapper.
 *
 *  Parent must remain alive and must not be reloaded while the
 *  nested Config is in use.
 *
 *  Missing key / wrong type / NULL config → NULL.
 *  Caller must config_destroy() the returned Config.
 */
Config* config_get_object(const Config* config, const char* key);
