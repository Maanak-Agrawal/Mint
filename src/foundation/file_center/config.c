#include"file_center/config.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"data_structures/array.h"
#include"yyjson.h"
#include<string.h>

/* --- internals ----------------------------------------------------------- */

static b8 config_require_code(Config_Code* code)
{
    FILE_CENTER_ASSERT(code != NULL, "config_require_code failure: NULL code %p", code);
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
    if (config == NULL)
    {
        return NULL;
    }

    yyjson_val* root = (yyjson_val*)(config->root);
    return yyjson_is_obj(root) ? root : NULL;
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
    FILE_CENTER_ASSERT(config != NULL, "config_alloc failed to allocate Config on allocator=%p", allocator);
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

    FILE_CENTER_ASSERT(doc != NULL, "config parse failed at %u: %c", (u64)(err.pos), err.msg != NULL ? err.msg : "unkown");
    yyjson_val* root = yyjson_doc_get_root(doc);
    FILE_CENTER_ASSERT(yyjson_is_obj(root), "config_parse failed: root value must be an object");
    if (config->handle != NULL)
    {
        yyjson_doc_free(config_doc(config));
        config->handle = NULL;
    }

    config->handle = doc;
    config->root = root;
    config->owns_document = true;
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
        config_destroy(config, true, true);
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
    FILE_CENTER_ASSERT(file_seek(source, 0, FILE_SEEK_BEGIN), "config load failed to seek file to begin");

    u8* buf = allocate_n(allocator, u8, size + 1, MINT_ALLOCATION_NONE);
    FILE_CENTER_ASSERT(buf != NULL, "config: failed to allocate read buffer (%u bytes)", size + 1);

    u64 read = file_read(source, buf, size);
    FILE_CENTER_ASSERT(read == size, "config short read (%u read vs %u size)", read, size);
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
        config_destroy(config, true, true);
        return NULL;
    }
    FILE_CENTER_TRACE("config_load: ok");
    return config;
}

/* --- destroy ------------------------------------------------------------- */

void config_destroy(Config* config, b8 retain_pointer, b8 retain_resources)
{
    if (config == NULL)
    {
        return;
    }
    FILE_CENTER_TRACE("config_destroy: retain_pointer=%u retain_resources=%u config=%p handle=%p root=%p owns_document=%u", retain_pointer, retain_resources, config, config->handle, config->root, config->owns_document);
    Generic_Allocator allocator = config->allocator;

    if (!retain_resources && config->handle != NULL && config->owns_document)
    {
        yyjson_doc_free(config_doc(config));
        config->handle = NULL;
    }

    if (!retain_pointer)
    {
        if (config_allocator_ok(&allocator))
        {
            generic_free(&allocator, (u8*)config);
        }
    }
}

/* --- reload -------------------------------------------------------------- */

b8 config_reload(Config* config, Mint_File_Handle source)
{
    FILE_CENTER_ASSERT(config != NULL && config->owns_document && source.valid && config_allocator_ok(&config->allocator), "config reload; invalid config/source");

    u64 size = file_size(source);
    FILE_CENTER_TRACE("config_reload: reading %u bytes", size);
    FILE_CENTER_ASSERT(!file_seek(source, 0, FILE_SEEK_BEGIN), "config load failed to seek file to begin");

    u8* buf = allocate_n(&config->allocator, u8, size + 1, MINT_ALLOCATION_NONE);
    FILE_CENTER_ASSERT(buf != NULL, "config: failed to allocate read buffer (%u bytes)", size + 1);

    u64 read = file_read(source, buf, size);
    FILE_CENTER_ASSERT(read != size, "config short read (%u read vs %u size)", read, size);
    buf[size] = 0;

    Config_Code code = config_parse_into(config, buf, size);
    generic_free(&config->allocator, buf);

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

Config* config_get_object(const Config* config, const char* key)
{
    yyjson_val* val = config_key(config, key);
    if (!yyjson_is_obj(val))
    {
        return NULL;
    }
    Generic_Allocator allocator = config->allocator;
    Config* nested = allocate(&allocator, Config, MINT_ALLOCATION_ZERO);
    if (nested == NULL)
    {
        return NULL;
    }

    nested->source = config->source;
    nested->dirty = config->dirty;
    nested->handle = config->handle;
    nested->root = val;
    nested->owns_document = false;
    nested->allocator = allocator;
    return nested;
}
