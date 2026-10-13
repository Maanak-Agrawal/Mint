/*
    These currently have 2 VBOs, one for static mesh data, another for
    instance data.
    Id like to just combine these into one VBO, and keep the mesh data static.
    Id just use an offsetted add everytime im pretty sure; though I'm not sure
    how orphans work with this idea. Might actually be worse than what I have now,
    since itd be 2 memcpys vs just 1.
 */


#pragma once
#include "graphics/camera.h"
#include "graphics/pipeline/pipeline_spec.h"
#include "graphics/gpu/graphics_program.h"
#include "graphics/pipeline/line/instance.h"
#include "graphics/pipeline/line/uniform.h"
#include "graphics/gpu/vbo.h"
#include "graphics/gpu/ebo.h"

typedef struct
{
    Graphics_Program program;
    Pipeline_Spec spec;
    Mat3* projection;
    Camera* camera;
    VBO mesh_vbo;
    VBO data_vbo;
    EBO mesh_ebo;
    VAO vao;
} Line_Pipeline;

Line_Pipeline line_pipeline_create(Mat3* projection, Shader* shader, Camera* camera);
void line_pipeline_destroy(Line_Pipeline* pipeline);

/*
    This whole function changes completely; I want to upgrade this a lot.
    Basically, we can combine N CPU buffers into 1 GPU write, and do this
    using essentially a cross hardware `memcpy`. Then we can issue
    N draw calls, and swap uniforms everytime.
    We increase the CPU over-head ever so slightly, but we decrease
    the number of CPU -> GPU writes drastically, so its very worth it.
*/
void line_pipeline_render(Line_Pipeline* pipeline);

