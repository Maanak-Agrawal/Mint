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
Mint_File_Handle* fc_file_load();
Config* fc_config_load();
Image* image_load();
Shader* shader_load();
Mesh* mesh_load();

// May be seperated into its own little module that lives right above the FC (pretty much just injecting into it)
void hotswap_register(Mint_File_Handle* file);
