#include"file_center/loaders/shader.h"
#include"file_center/file_center.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"core/memory_context.h"
#include"allocators/freelist.h"
#include"util/path.h"
#include"data_structures/string.h"
#include"platform/file.h"
#include"graphics/shader.h"

String_View* fc_shader_cache_key(const char* vertex_path, const char* fragment_path)
{
    String_View* vert_key = path_intern_key(path_from_cstr(vertex_path));
    String_View* frag_key = path_intern_key(path_from_cstr(fragment_path));
    if (vert_key == NULL || frag_key == NULL)
    {
        return NULL;
    }

    String combined = string_create(vert_key->chars);
    if (combined.chars == NULL)
    {
        return NULL;
    }
    string_concat(&combined, "|");
    string_concat(&combined, frag_key->chars);

    String_View* key = string_intern(combined.chars);
    string_destroy(&combined);
    FILE_CENTER_TRACE("fc_shader_cache_key: '%c'", key != NULL ? key->chars : "(null)");
    return key;
}

/*
 *  Absolute → open as-is. Relative → try each search root (probe then fc_file_load);
 *  if none succeed, fall back to CWD-relative path.
 */
static Mint_File_Handle* fc_shader_open(Array* roots, const char* path)
{
    String_View path_view = path_from_cstr(path);
    if (path_is_absolute(path_view) || roots == NULL || roots->length == 0)
    {
        return fc_file_load(path, FILE_READ);
    }

    for (u64 i = 0; i < roots->length; i++)
    {
        String_View* root = (String_View*)array_get(roots, i);
        if (root == NULL || root->chars == NULL)
        {
            continue;
        }

        String joined = path_join(*root, path_view);
        if (joined.chars == NULL)
        {
            continue;
        }

        Mint_File_Handle probe = file_open(joined.chars, FILE_READ);
        if (probe.valid)
        {
            file_close(&probe);
            Mint_File_Handle* handle = fc_file_load(joined.chars, FILE_READ);
            string_destroy(&joined);
            if (handle != NULL)
            {
                return handle;
            }
            break;
        }
        string_destroy(&joined);
    }

    return fc_file_load(path, FILE_READ);
}

void* fc_make_shader(String_View* key, void* user)
{
    (void)key;
    Shader_Load_Ctx* ctx = (Shader_Load_Ctx*)user;

    Mint_File_Handle* vertex = fc_shader_open(ctx->search_directories, ctx->vertex_path);
    if (vertex == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to open vertex shader '%c'", ctx->vertex_path);
        return NULL;
    }

    Mint_File_Handle* fragment = fc_shader_open(ctx->search_directories, ctx->fragment_path);
    if (fragment == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to open fragment shader '%c'", ctx->fragment_path);
        return NULL;
    }

    Shader* shader = flallocate(memory_context.persistent_heap, Shader, MINT_ALLOCATION_ZERO);
    if (shader == NULL)
    {
        FILE_CENTER_ERROR("shader_load: failed to allocate Shader");
        return NULL;
    }

    shader->dirty = false;
    shader->vertex = *vertex;
    shader->fragment = *fragment;
    FILE_CENTER_TRACE(
        "fc_make_shader: vert='%c' frag='%c'",
        ctx->vertex_path, ctx->fragment_path
    );
    return shader;
}

void fc_shader_destroy(void* ptr)
{
    Shader* shader = (Shader*)ptr;
    if (shader == NULL)
    {
        return;
    }

    FILE_CENTER_TRACE("fc_shader_destroy: shader=%p", shader);
    freelist_free(memory_context.persistent_heap, (b8*)shader);
}
