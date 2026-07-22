#pragma once
#include"platform/file.h"
#include"file_center/config.h"
#include"graphics/image.h"
#include"graphics/mesh.h"
#include"graphics/shader.h"

/*
 *  Path-keyed asset registry: open once, cache by canonical key, own until shutdown.
 *  Requires memory_context. Call init before any load; shut graphics down before FC.
 */
typedef struct File_Center File_Center;

#define ASSET_TYPE_COUNT 4
typedef enum
{
    ASSET_TYPE_CONFIG = 0,
    ASSET_TYPE_IMAGE = 1,
    ASSET_TYPE_SHADER = 2,
    ASSET_TYPE_MESH = 3,
} Asset_Type;


/* Non-NULL after init; NULL after shutdown (or before first init). */
extern File_Center* fc;

/*
 *  Create the five storages (files / configs / images / shaders / meshes)
 *  and point fc at the process-wide File_Center. Registers the FILE_CENTER log channel.
 */
void file_center_init(const char* config_path);

/*
 *  Destroy typed assets then file handles (meshes → shaders → images → configs → files).
 *  Idempotent when fc is already NULL (logs a warning).
 */
void file_center_shutdown();

/*
 *  Open `path` and register it under a canonical (normalized + interned) key.
 *  Cache hit returns the existing handle; mismatched File_Mode → NULL + error.
 *  FC owns the returned handle (closed/freed in file_center_shutdown).
 *  NULL if FC is uninitialized, path is NULL/empty, open fails, or allocation fails.
 */
Mint_File_Handle* fc_file_load(const char* path, File_Mode mode);

/*
 *  Load JSON config at `path` (FILE_READ) via fc_file_load + config_load.
 *  Cached by canonical path; FC owns the Config (destroyed on shutdown).
 *  NULL on failure.
 */
Config* fc_config_load(const char* path);

/*
 *  Load image at `path` (FILE_READ) via fc_file_load + stb decode.
 *  Cached by canonical path; FC owns the Image and pixel bytes (destroyed on shutdown).
 *  Only 3-channel (RGB) and 4-channel (RGBA8) images succeed; others → NULL.
 *  NULL on failure.
 */
Image* image_load(const char* path);

/*
 *  Load a vertex + fragment shader pair (FILE_READ) via fc_file_load.
 *  Cached by canonical "vert|frag" key; FC owns the Shader (destroyed on shutdown).
 *  File handles stay registered in the file map (not closed with the Shader).
 *
 *  Relative paths (including those with '/') are resolved under each entry in
 *  shader_paths from the boot config; first existing join wins. Absolute paths
 *  and failed search resolution fall back to CWD-relative open.
 *  NULL on failure.
 */
Shader* shader_load(const char* vertex_path, const char* fragment_path);

/*
 *  Load a Wavefront OBJ mesh at `path` (FILE_READ) via fc_file_load + fast_obj.
 *  Cached by canonical path; FC owns the Mesh and its vertex/index buffers
 *  (freed on file_center_shutdown). NULL on failure.
 *
 *  Output: tightly packed xyz floats; fan-triangulated u32 indices (0-based).
 *  Drops fast_obj's dummy vertex 0; positions only (no UV/normals/materials).
 *  Non-OBJ formats are not supported.
 */
Mesh* mesh_load(const char* path);

// Hot reload features are very slow because they need to call OS functions for each swappable file. FPS Drops will most certainly happen when using this; so be careful.

void hotswap_register(String_View* path, Asset_Type type);

void hotswap_register_shader(String_View *vertex_path, String_View *fragment_path);

void hotswap_check();
