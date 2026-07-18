#pragma once
#include"platform/file.h"
#include"file_center/config.h"
#include"graphics/image.h"
#include"graphics/mesh.h"
#include"graphics/shader.h"

typedef struct File_Center File_Center;
extern File_Center* fc;

void file_center_init();
void file_center_shutdown();

/*
 *  Open `path` and register it under a canonical (normalized + interned) key.
 *  Returns the existing handle if that key is already loaded.
 *  FC owns the returned handle; it is closed/freed in file_center_shutdown.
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
 *  Cached by canonical path; FC owns the Image (destroyed on shutdown).
 *  NULL on failure.
 */
Image* image_load(const char* path);

/*
 *  Load a vertex + fragment shader pair (FILE_READ) via fc_file_load.
 *  Cached by canonical "vert|frag" key; FC owns the Shader (destroyed on shutdown).
 *  File handles stay registered in the file map (not closed with the Shader).
 *  NULL on failure.
 */
Shader* shader_load(const char* vertex_path, const char* fragment_path);

/*
 *  Load a Wavefront OBJ mesh at `path` (FILE_READ) via fc_file_load + fast_obj.
 *  Cached by canonical path; FC owns the Mesh and its vertex/index buffers
 *  (freed on file_center_shutdown). NULL on failure (always paired with FILE_CENTER_ERROR).
 *
 *  Output layout:
 *    - vertices: tightly packed xyz floats (one triplet per unique OBJ "v")
 *    - vertex_indices: fan-triangulated u32 indices into that vertex list
 *
 *  fast_obj note (why some logs mention dummy / "v" lines):
 *    fast_obj always reserves index 0 as an empty dummy vertex. Real OBJ
 *    vertices are 1-based. We drop the dummy when copying into Mesh, so
 *    Mesh indices are 0-based. position_count == 1 means "dummy only".
 *
 *  FILE_CENTER_ERROR messages you may see:
 *    - File Center is not initialized
 *    - path is NULL or empty
 *    - failed to intern path key
 *    - failed to open source for '<path>'
 *        (fc_file_load already logged the open failure)
 *    - could not parse OBJ file '<path>' (missing, unreadable, or invalid)
 *        fast_obj_read returned NULL
 *    - OBJ '<path>' has no vertex positions (no usable 'v' lines)
 *        file parsed but only the dummy vertex exists
 *    - OBJ '<path>' has no faces with 3+ vertices (nothing to draw)
 *        no "f" faces that can become triangles (need at least a triangle/quad/…)
 *    - out of memory allocating … for '<path>'
 *    - OBJ '<path>' face N references a missing/out-of-range vertex
 *        an "f" line points at a vertex index that does not exist
 */
Mesh* mesh_load(const char* path);

/*
 *  Hot-reload registration is not implemented yet.
 *  Call is a no-op that logs a warning so clients can link against the API.
 */
void hotswap_register(Mint_File_Handle* file);
