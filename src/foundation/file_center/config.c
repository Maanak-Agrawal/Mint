#include"file_center/config.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"data_structures/array.h"
#include"yyjson.h"
#include<string.h>

/* --- internals ----------------------------------------------------------- */

static b8 config_require_code(Config_Code* code)
{
    if (code == NULL)
    {
        FILE_CENTER_ERROR("config: Config_Code* is NULL");
        return false;
    }
    return true;
}

static b8 config_allocator_ok(const Generic_Allocator* allocator)
{
    return allocator != NULL
        && allocator->alloc != NULL
        && allocator->free != NULL;
}

static yyjson_doc* config_doc(const Config* config)
{
    if (config == NULL)
    {
        return NULL;
    }
    return (yyjson_doc*)config->handle;
}

static yyjson_val* config_root_obj(const Config* config)
{
    yyjson_doc* doc = config_doc(config);
    if (doc == NULL)
    {
        return NULL;
    }

    yyjson_val* root = yyjson_doc_get_root(doc);
    if (!yyjson_is_obj(root))
    {
        return NULL;
    }
    return root;
}

static yyjson_val* config_key(const Config* config, const char* key)
{
    if (key == NULL)
    {
        return NULL;
    }

    yyjson_val* root = config_root_obj(config);
    if (root == NULL)
    {
        return NULL;
    }
    return yyjson_obj_get(root, key);
}

static Config* config_alloc(Generic_Allocator* allocator, Config_Code* code)
{
    Config* config = allocate(allocator, Config, MINT_ALLOCATION_ZERO);
    if (config == NULL)
    {
        FILE_CENTER_ERROR("config: failed to allocate Config");
        *code = CONFIG_ERROR_MEMORY;
        return NULL;
    }
    config->allocator = *allocator;
    return config;
}

static Config_Code config_parse_into(Config* config, const void* bytes, u64 length)
{
    const char* text = (const char*)bytes;
    if (length == 0)
    {
        length = (u64)strlen(text);
    }

    yyjson_read_err err;
    memset(&err, 0, sizeof(err));

    yyjson_doc* doc = yyjson_read_opts(
        (char*)(void*)(size_t)(const void*)text,
        (size_t)length,
        0,
        NULL,
        &err
    );

    if (doc == NULL)
    {
        FILE_CENTER_ERROR("config: parse failed at %u: %c", (u64)err.pos, err.msg != NULL ? err.msg : "unknown");
        return CONFIG_ERROR_PARSE;
    }

    yyjson_val* root = yyjson_doc_get_root(doc);
    if (!yyjson_is_obj(root))
    {
        yyjson_doc_free(doc);
        FILE_CENTER_ERROR("config: root value must be an object");
        return CONFIG_ERROR_PARSE;
    }

    if (config->handle != NULL)
    {
        yyjson_doc_free(config_doc(config));
        config->handle = NULL;
    }

    config->handle = doc;
    config->dirty = false;
    FILE_CENTER_TRACE("config: parsed root object (%u top-level keys)", (u64)yyjson_obj_size(root));
    return CONFIG_OK;
}

/* --- parse --------------------------------------------------------------- */

Config* config_parse(const void* bytes, u64 length, Generic_Allocator* allocator, Config_Code* code)
{
    if (!config_require_code(code))
    {
        return NULL;
    }

    if (bytes == NULL || !config_allocator_ok(allocator))
    {
        *code = CONFIG_ERROR_INVALID_INPUT;
        return NULL;
    }

    Config* config = config_alloc(allocator, code);
    if (config == NULL)
    {
        return NULL;
    }

    *code = config_parse_into(config, bytes, length);
    if (*code != CONFIG_OK)
    {
        config_destroy(config);
        return NULL;
    }
    FILE_CENTER_TRACE("config_parse: ok (%u bytes)", length != 0 ? length : (u64)strlen((const char*)bytes));
    return config;
}

/* --- load ---------------------------------------------------------------- */

Config* config_load(Mint_File_Handle source, Generic_Allocator* allocator, Config_Code* code)
{
    if (!config_require_code(code))
    {
        return NULL;
    }

    if (!source.valid || !config_allocator_ok(allocator))
    {
        *code = CONFIG_ERROR_INVALID_INPUT;
        return NULL;
    }

    u64 size = file_size(source);
    FILE_CENTER_TRACE("config_load: reading %u bytes", size);
    if (!file_seek(source, 0, FILE_SEEK_BEGIN))
    {
        FILE_CENTER_ERROR("config: failed to seek file to begin");
        *code = CONFIG_ERROR_READ;
        return NULL;
    }

    u8* buf = allocate_n(allocator, u8, size + 1, MINT_ALLOCATION_NONE);
    if (buf == NULL)
    {
        FILE_CENTER_ERROR("config: failed to allocate read buffer (%u bytes)", size + 1);
        *code = CONFIG_ERROR_MEMORY;
        return NULL;
    }

    u64 read = file_read(source, buf, size);
    if (read != size)
    {
        generic_free(allocator, buf);
        FILE_CENTER_ERROR("config: short read (%u / %u)", read, size);
        *code = CONFIG_ERROR_READ;
        return NULL;
    }
    buf[size] = 0;

    Config* config = config_alloc(allocator, code);
    if (config == NULL)
    {
        generic_free(allocator, buf);
        return NULL;
    }

    config->source = source;
    *code = config_parse_into(config, buf, size);
    generic_free(allocator, buf);

    if (*code != CONFIG_OK)
    {
        FILE_CENTER_TRACE("config_load: parse failed, destroying config");
        config_destroy(config);
        return NULL;
    }
    FILE_CENTER_TRACE("config_load: ok");
    return config;
}

/* --- destroy ------------------------------------------------------------- */

void config_destroy(Config* config)
{
    if (config == NULL)
    {
        return;
    }

    FILE_CENTER_TRACE("config_destroy: config=%p handle=%p", config, config->handle);

    Generic_Allocator allocator = config->allocator;

    if (config->handle != NULL)
    {
        yyjson_doc_free(config_doc(config));
        config->handle = NULL;
    }

    if (config_allocator_ok(&allocator))
    {
        generic_free(&allocator, (u8*)config);
    }
}

/* --- reload -------------------------------------------------------------- */

b8 config_reload(Config* config, Mint_File_Handle source)
{
    if (config == NULL || !source.valid || !config_allocator_ok(&config->allocator))
    {
        FILE_CENTER_ERROR("config_reload: invalid config or source");
        return false;
    }

    u64 size = file_size(source);
    FILE_CENTER_TRACE("config_reload: reading %u bytes", size);
    if (!file_seek(source, 0, FILE_SEEK_BEGIN))
    {
        FILE_CENTER_ERROR("config_reload: failed to seek file to begin");
        return false;
    }

    u8* buf = allocate_n(&config->allocator, u8, size + 1, MINT_ALLOCATION_NONE);
    if (buf == NULL)
    {
        FILE_CENTER_ERROR("config_reload: failed to allocate read buffer (%u bytes)", size + 1);
        return false;
    }

    u64 read = file_read(source, buf, size);
    if (read != size)
    {
        generic_free(&config->allocator, buf);
        FILE_CENTER_ERROR("config_reload: short read (%u / %u)", read, size);
        return false;
    }
    buf[size] = 0;

    Config_Code code = config_parse_into(config, buf, size);
    generic_free(&config->allocator, buf);
    if (code != CONFIG_OK)
    {
        FILE_CENTER_ERROR("config_reload: parse failed (code %i)", (i64)code);
        return false;
    }

    config->source = source;
    config->dirty = true;
    FILE_CENTER_TRACE("config_reload: ok");
    return true;
}

/* --- getters ------------------------------------------------------------- */

b8 config_get_bool(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (!yyjson_is_bool(val))
    {
        return false;
    }
    return yyjson_get_bool(val) ? true : false;
}

i64 config_get_i64(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (yyjson_is_sint(val))
    {
        return (i64)yyjson_get_sint(val);
    }
    if (yyjson_is_uint(val))
    {
        return (i64)yyjson_get_uint(val);
    }
    if (yyjson_is_real(val))
    {
        return (i64)yyjson_get_real(val);
    }
    return 0;
}

u64 config_get_u64(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (yyjson_is_uint(val))
    {
        return (u64)yyjson_get_uint(val);
    }
    if (yyjson_is_sint(val))
    {
        i64 s = (i64)yyjson_get_sint(val);
        return s < 0 ? 0 : (u64)s;
    }
    if (yyjson_is_real(val))
    {
        f64 r = (f64)yyjson_get_real(val);
        return r < 0.0 ? 0 : (u64)r;
    }
    return 0;
}

u32 config_get_u32(const Config* config, const char* key)
{
    u64 v = config_get_u64(config, key);
    if (v > 0xFFFFFFFFu)
    {
        return 0xFFFFFFFFu;
    }
    return (u32)v;
}

f32 config_get_f32(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (!yyjson_is_num(val))
    {
        return 0.0f;
    }
    return (f32)yyjson_get_num(val);
}

String_View config_get_string(const Config* config, const char* key)
{
    String_View view;
    view.chars = NULL;
    view.length = 0;

    yyjson_val* val = config_key(config, key);
    if (!yyjson_is_str(val))
    {
        return view;
    }

    view.chars = yyjson_get_str(val);
    view.length = (u64)yyjson_get_len(val);
    return view;
}

Array* config_get_keys(const Config* config)
{
    yyjson_val* root = config_root_obj(config);
    if (root == NULL)
    {
        return NULL;
    }

    size_t count = yyjson_obj_size(root);
    Array* keys = arr_create_reserve(String_View, Array_Value, count > 0 ? (u64)count : 1);
    if (keys == NULL)
    {
        return NULL;
    }

    size_t idx, max;
    yyjson_val* key;
    yyjson_val* val;
    yyjson_obj_foreach(root, idx, max, key, val)
    {
        String_View view;
        view.chars = yyjson_get_str(key);
        view.length = (u64)yyjson_get_len(key);
        array_push(keys, &view);
    }
    FILE_CENTER_TRACE("config_get_keys: %u keys", keys->length);
    return keys;
}

Array* config_get_string_array(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (!yyjson_is_arr(val))
    {
        return NULL;
    }

    size_t count = yyjson_arr_size(val);
    Array* strings = arr_create_reserve(String_View, Array_Value, count > 0 ? (u64)count : 1);
    if (strings == NULL)
    {
        return NULL;
    }

    size_t idx, max;
    yyjson_val* elem;
    yyjson_arr_foreach(val, idx, max, elem)
    {
        if (!yyjson_is_str(elem))
        {
            continue;
        }
        String_View view;
        view.chars = yyjson_get_str(elem);
        view.length = (u64)yyjson_get_len(elem);
        array_push(strings, &view);
    }
    FILE_CENTER_TRACE("config_get_string_array: key='%c' %u strings", key, strings->length);
    return strings;
}

Array* config_get_float_array(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (!yyjson_is_arr(val))
    {
        return NULL;
    }

    size_t count = yyjson_arr_size(val);
    Array* floats = arr_create_reserve(f32, Array_Value, count > 0 ? (u64)count : 1);
    if (floats == NULL)
    {
        return NULL;
    }

    size_t idx, max;
    yyjson_val* elem;
    yyjson_arr_foreach(val, idx, max, elem)
    {
        if (!yyjson_is_num(elem))
        {
            continue;
        }

        f32 value = (f32)yyjson_get_num(elem);
        array_push(floats, &value);
    }

    FILE_CENTER_TRACE("config_get_float_array: key='%c' %u floats", key, floats->length);
    return floats;
}

Vec2 config_get_vec2(const Config* config, const char* key)
{
    Array* v = config_get_float_array(config, key);
    Vec2 vec = vec2(*(f32*)array_get(v, 0), *(f32*)array_get(v, 1));
    array_destroy(v);
    return  vec;
}
