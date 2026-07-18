#include"mint_test.h"
#include"file_center/file_center.h"
#include"file_center/config.h"
#include"graphics/image.h"
#include"graphics/mesh.h"
#include"graphics/shader.h"
#include<string.h>

#define FIXTURE_JSON   "tests/fixtures/sample.json"
#define FIXTURE_OBJ    "tests/fixtures/sample.obj"
#define FIXTURE_PNG    "tests/fixtures/sample.png"
#define FIXTURE_VERT   "tests/fixtures/vert.glsl"
#define FIXTURE_FRAG   "tests/fixtures/frag.glsl"

static void test_config_parse(void)
{
    const char* json = "{ \"flag\": true, \"count\": 42, \"name\": \"mint\" }";
    Config_Code code = CONFIG_ERROR_PARSE;
    Config* config = config_parse(json, 0, &memory_context.persistent_heap_generic, &code);
    ENGINE_ASSERT(config != NULL && code == CONFIG_OK, "config_parse");
    ENGINE_ASSERT(config_get_bool(config, "flag") == true, "config_get_bool");
    ENGINE_ASSERT(config_get_i64(config, "count") == 42, "config_get_i64");
    String_View name = config_get_string(config, "name");
    ENGINE_ASSERT(string_view_equals(name, string_view_from_cstr("mint")), "config_get_string");
    config_destroy(config);
}

static void test_fc_file_and_config(void)
{
    Mint_File_Handle* a = fc_file_load(FIXTURE_JSON, FILE_READ);
    ENGINE_ASSERT(a != NULL && a->valid, "fc_file_load");
    Mint_File_Handle* b = fc_file_load(FIXTURE_JSON, FILE_READ);
    ENGINE_ASSERT(a == b, "fc_file_load cache hit");

    Config* cfg = fc_config_load(FIXTURE_JSON);
    ENGINE_ASSERT(cfg != NULL, "fc_config_load");
    ENGINE_ASSERT(config_get_u32(cfg, "width") == 800, "fc config width");
    ENGINE_ASSERT(config_get_bool(cfg, "enabled") == true, "fc config enabled");
    Config* again = fc_config_load(FIXTURE_JSON);
    ENGINE_ASSERT(cfg == again, "fc_config_load cache hit");
}

static void test_fc_image(void)
{
    Image* img = image_load(FIXTURE_PNG);
    ENGINE_ASSERT(img != NULL, "image_load");
    ENGINE_ASSERT(img->width == 2 && img->height == 2, "image size");
    ENGINE_ASSERT(img->channels == IMAGE_FORMAT_RGBA8, "image channels");
    ENGINE_ASSERT(img->bytes != NULL, "image bytes");
    Image* again = image_load(FIXTURE_PNG);
    ENGINE_ASSERT(img == again, "image_load cache hit");
}

static void test_fc_shader(void)
{
    Shader* shader = shader_load(FIXTURE_VERT, FIXTURE_FRAG);
    ENGINE_ASSERT(shader != NULL, "shader_load");
    ENGINE_ASSERT(shader->vertex.valid && shader->fragment.valid, "shader handles");
    Shader* again = shader_load(FIXTURE_VERT, FIXTURE_FRAG);
    ENGINE_ASSERT(shader == again, "shader_load cache hit");
}

static void test_fc_mesh(void)
{
    Mesh* mesh = mesh_load(FIXTURE_OBJ);
    ENGINE_ASSERT(mesh != NULL, "mesh_load");
    ENGINE_ASSERT(mesh->vertices != NULL && mesh->vertex_count >= 3, "mesh verts");
    ENGINE_ASSERT(mesh->vertex_indices != NULL && mesh->index_count >= 3, "mesh indices");
    Mesh* again = mesh_load(FIXTURE_OBJ);
    ENGINE_ASSERT(mesh == again, "mesh_load cache hit");
}

int main(void)
{
    mint_test_boot_memory();
    file_center_init();

    test_config_parse();
    test_fc_file_and_config();
    test_fc_image();
    test_fc_shader();
    test_fc_mesh();

    file_center_shutdown();
    ENGINE_INFO("test_file_center: ok");
    mint_test_shutdown_memory();
    return 0;
}
