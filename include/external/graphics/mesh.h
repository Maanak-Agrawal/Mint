#pragma once
#include"core/types.h"
#include "platform/file.h"

/*
 *  CPU mesh description: optional source file, vertex/index buffers, and counts.
 *  Used by pipelines to upload shared geometry; not a File Center asset type yet.
 */
typedef struct
{
    Mint_File_Handle source;
    b8 dirty;
    const f32* vertices;
    const u32* vertex_indices;
    u32 vertex_count;
    u32 index_count;
} Mesh;

/*
 *  Unit quad in local space (−0.5…0.5), two triangles (4 verts, 6 indices).
 *  Shared by the rectangle pipeline as mesh VBO/EBO; VAO attrib 0, divisor 0.
 */
static Mesh rectangle_mesh = (Mesh){
    .source = (Mint_File_Handle){.valid=false},
    .dirty = false,
    .vertices = (f32[]){
        -0.5,   -0.5,
        0.5,    -0.5,
        0.5,    0.5,
        -0.5,   0.5,
    },
    .vertex_indices = (u32[]){
        0, 1, 2,
        2, 3, 0
    },
    .vertex_count = 4,
    .index_count = 6,
};
