#include"mint_test.h"
#include"file_center/hotswap/hotswap.h"
#include"file_center/file_center.h"
#include"file_center/asset_storage.h"
#include"file_center/config.h"
#include"graphics/image.h"
#include"graphics/mesh.h"
#include"graphics/shader.h"
#include"platform/file.h"
#include"util/path.h"
#include<string.h>
#include "file_center/loaders/config.h"
#include "file_center/loaders/shader.h"
#include "file_center/loaders/image.h"
#include "file_center/loaders/mesh.h"
#include "file_center/loaders/file.h"

#define FIXTURE_JSON   "tests/fixtures/sample.json"
#define FIXTURE_OBJ    "tests/fixtures/sample.obj"
#define FIXTURE_PNG    "tests/fixtures/sample.png"
#define FIXTURE_VERT   "tests/fixtures/vert.glsl"
#define FIXTURE_FRAG   "tests/fixtures/frag.glsl"
#define FC_BOOT_CONFIG "data/configs/file_center.json"
#define FC_BOOT_BARE   "file_center.json"

static void test_config_parse(void)
{
    const char* json =
        "{ \"flag\": true, \"count\": 42, \"name\": \"mint\", "
        "\"dirs\": [\"a/\", \"b/\", \"c/\"], "
        "\"empty\": [], "
        "\"mixed\": [\"ok\", 1, \"two\"] }";
    Config_Code code = CONFIG_ERROR_PARSE;
    Config* config = config_parse(json, 0, &memory_context.persistent_heap_generic, &code);
    ENGINE_ASSERT(config != NULL && code == CONFIG_OK, "config_parse");
    ENGINE_ASSERT(config_get_bool(config, "flag") == true, "config_get_bool");
    ENGINE_ASSERT(config_get_i64(config, "count") == 42, "config_get_i64");
    String_View name = config_get_string(config, "name");
    ENGINE_ASSERT(string_view_equals(name, string_view_from_cstr("mint")), "config_get_string");

    Array* keys = config_get_keys(config);
    ENGINE_ASSERT(keys != NULL && keys->length == 6, "config_get_keys count");
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(keys, 0), string_view_from_cstr("flag")),
        "config_get_keys[0]"
    );
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(keys, 1), string_view_from_cstr("count")),
        "config_get_keys[1]"
    );
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(keys, 2), string_view_from_cstr("name")),
        "config_get_keys[2]"
    );
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(keys, 3), string_view_from_cstr("dirs")),
        "config_get_keys[3]"
    );
    array_destroy(keys);

    Array* dirs = config_get_string_array(config, "dirs");
    ENGINE_ASSERT(dirs != NULL && dirs->length == 3, "config_get_string_array count");
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(dirs, 0), string_view_from_cstr("a/")),
        "config_get_string_array[0]"
    );
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(dirs, 1), string_view_from_cstr("b/")),
        "config_get_string_array[1]"
    );
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(dirs, 2), string_view_from_cstr("c/")),
        "config_get_string_array[2]"
    );
    array_destroy(dirs);

    Array* empty = config_get_string_array(config, "empty");
    ENGINE_ASSERT(empty != NULL && empty->length == 0, "config_get_string_array empty");
    array_destroy(empty);

    Array* mixed = config_get_string_array(config, "mixed");
    ENGINE_ASSERT(mixed != NULL && mixed->length == 2, "config_get_string_array skips non-strings");
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(mixed, 0), string_view_from_cstr("ok")),
        "config_get_string_array mixed[0]"
    );
    ENGINE_ASSERT(
        string_view_equals(*(String_View*)array_get(mixed, 1), string_view_from_cstr("two")),
        "config_get_string_array mixed[1]"
    );
    array_destroy(mixed);

    ENGINE_ASSERT(config_get_string_array(config, "missing") == NULL, "config_get_string_array missing");
    ENGINE_ASSERT(config_get_string_array(config, "name") == NULL, "config_get_string_array wrong type");

    config_destroy(config, true, true);
}

static void test_fc_file_and_config(void)
{
    Mint_File_Handle* a = fc_file_load(FIXTURE_JSON, FILE_READ);
    ENGINE_ASSERT(a != NULL && a->valid, "fc_file_load");
    Mint_File_Handle* b = fc_file_load(FIXTURE_JSON, FILE_READ);
    ENGINE_ASSERT(a == b, "fc_file_load cache hit");
    ENGINE_ASSERT(
        fc_file_load(FIXTURE_JSON, FILE_READ_WRITE) == NULL,
        "fc_file_load mode mismatch"
    );

    Config* cfg = fc_config_load(FIXTURE_JSON);
    ENGINE_ASSERT(cfg != NULL, "fc_config_load full path");
    ENGINE_ASSERT(config_get_u32(cfg, "width") == 800, "fc config width");
    ENGINE_ASSERT(config_get_bool(cfg, "enabled") == true, "fc config enabled");
    Config* again = fc_config_load(FIXTURE_JSON);
    ENGINE_ASSERT(cfg == again, "fc_config_load cache hit");
}

static void test_fc_config_search_paths(void)
{
    Config* bare = fc_config_load(FC_BOOT_BARE);
    ENGINE_ASSERT(bare != NULL, "fc_config_load bare name via config_paths");

    Array* config_paths = config_get_string_array(bare, "config_paths");
    ENGINE_ASSERT(config_paths != NULL && config_paths->length == 1, "boot config_paths count");
    ENGINE_ASSERT(
        string_view_equals(
            *(String_View*)array_get(config_paths, 0),
            string_view_from_cstr("data/configs/")
        ),
        "boot config_paths[0]"
    );
    array_destroy(config_paths);

    Config* full = fc_config_load(FC_BOOT_CONFIG);
    ENGINE_ASSERT(full != NULL, "fc_config_load boot full path");
    /* Bare get walks config_paths joins, so it hits the full-path boot entry. */
    ENGINE_ASSERT(bare == full, "bare name resolves to full-path cache via config_paths");

    Config* bare_again = fc_config_load(FC_BOOT_BARE);
    ENGINE_ASSERT(bare_again == bare, "bare name cache hit");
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
    ENGINE_ASSERT(shader->vertex->valid && shader->fragment->valid, "shader handles");
    Shader* again = shader_load(FIXTURE_VERT, FIXTURE_FRAG);
    ENGINE_ASSERT(shader == again, "shader_load cache hit");

    /* Relative to boot shader_paths (src/graphics/pipelines/). */
    Shader* rect = shader_load("rectangle/rectangle.vert", "rectangle/rectangle.frag");
    ENGINE_ASSERT(rect != NULL, "shader_load under shader_paths");
    ENGINE_ASSERT(rect->vertex->valid && rect->fragment->valid, "rectangle shader handles");
    Shader* rect_again = shader_load("rectangle/rectangle.vert", "rectangle/rectangle.frag");
    ENGINE_ASSERT(rect == rect_again, "shader_paths relative cache hit");
    ENGINE_ASSERT(rect != shader, "fixture vs rectangle are distinct pairs");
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

static void test_config_reload(void)
{
    Config_Code code = CONFIG_ERROR_PARSE;
    Config* config = config_parse(
        "{ \"width\": 1 }",
        0,
        &memory_context.persistent_heap_generic,
        &code
    );
    ENGINE_ASSERT(config != NULL && code == CONFIG_OK, "config_reload setup parse");
    ENGINE_ASSERT(config_get_u32(config, "width") == 1, "config_reload initial width");

    Mint_File_Handle source = file_open(FIXTURE_JSON, FILE_READ);
    ENGINE_ASSERT(source.valid, "config_reload open fixture");
    ENGINE_ASSERT(config_reload(config, source), "config_reload success");
    ENGINE_ASSERT(config->dirty == true, "config_reload sets dirty");
    ENGINE_ASSERT(config_get_u32(config, "width") == 800, "config_reload new width");
    file_close(&source);
    config_destroy(config, true, true);
}

static void test_hotswap_bare_config(void)
{
    String_View bare = string_view_from_cstr("log.json");
    hotswap_register(&bare, ASSET_TYPE_CONFIG);

    Config* cfg = fc_config_load("log.json");
    ENGINE_ASSERT(cfg != NULL, "hotswap bare log.json load");
    ENGINE_ASSERT(cfg->dirty == false, "hotswap register clears dirty");

    hotswap_check();
    ENGINE_ASSERT(cfg->dirty == false, "hotswap_check preserves clean when unchanged");
}

static void test_hotswap_register(void)
{
    String_View path = string_view_from_cstr(FIXTURE_JSON);
    hotswap_register(&path, ASSET_TYPE_CONFIG);
    hotswap_register(NULL, ASSET_TYPE_CONFIG);

    String_View empty = string_view_from_cstr("");
    hotswap_register(&empty, ASSET_TYPE_IMAGE);
    hotswap_register(&path, (Asset_Type)ASSET_TYPE_COUNT);
}

static void test_asset_storage_resolve(void)
{
    Array* shader_roots = arr_create_reserve(String_View, Array_Value, 1);
    String_View* shader_root = path_intern_key(path_from_cstr("src/graphics/pipelines/"));
    ENGINE_ASSERT(shader_root != NULL, "intern shader root");
    array_push(shader_roots, shader_root);

    Asset_Storage shaders = asset_storage_create_mac(4, "TestShader", Shader, shader_roots, fc_shader_destroy);
    String_View rel = string_view_from_cstr("rectangle/rectangle.vert");
    Asset_Resolved r = asset_storage_resolve(&shaders, &rel);
    ENGINE_ASSERT(r.resolved != NULL && r.resolved->chars != NULL, "resolve relative shader");
    ENGINE_ASSERT(file_info(r.resolved->chars).exists, "resolved shader path exists");
    ENGINE_ASSERT(r.asset == NULL, "resolve without cache put");

    String_View* under = asset_storage_resolve_path(shader_roots, &rel);
    ENGINE_ASSERT(under != NULL && under == r.resolved, "resolve_under matches resolve path");

    asset_storage_destroy(&shaders);

    Array* config_roots = arr_create_reserve(String_View, Array_Value, 1);
    String_View* config_root = path_intern_key(path_from_cstr("data/configs/"));
    ENGINE_ASSERT(config_root != NULL, "intern config root");
    array_push(config_roots, config_root);

    Asset_Storage configs = asset_storage_create_mac(4, "TestConfig", Config, config_roots, fc_config_destroy);
    String_View bare = string_view_from_cstr(FC_BOOT_BARE);
    Asset_Resolved bare_r = asset_storage_resolve(&configs, &bare);
    ENGINE_ASSERT(bare_r.resolved != NULL, "resolve bare config");
    ENGINE_ASSERT(file_info(bare_r.resolved->chars).exists, "resolved bare config exists");
    asset_storage_destroy(&configs);
}

static void test_hotswap_relative_shader(void)
{
    String_View vert = string_view_from_cstr("rectangle/rectangle.vert");
    String_View frag = string_view_from_cstr("rectangle/rectangle.frag");
    hotswap_register_shader(&vert, &frag);

    Shader* shader = shader_load("rectangle/rectangle.vert", "rectangle/rectangle.frag");
    ENGINE_ASSERT(shader != NULL, "hotswap relative shader_load");
    ENGINE_ASSERT(shader->dirty == false, "hotswap register clears dirty");

    hotswap_check();
    ENGINE_ASSERT(shader->dirty == false, "hotswap_check preserves clean when unchanged");
}

int main(void)
{
    mint_test_boot_memory();
    file_center_init(FC_BOOT_CONFIG);

    test_config_parse();
    test_config_reload();
    test_fc_file_and_config();
    test_fc_config_search_paths();
    test_fc_image();
    test_fc_shader();
    test_fc_mesh();
    test_asset_storage_resolve();
    test_hotswap_register();
    test_hotswap_bare_config();
    test_hotswap_relative_shader();

    file_center_shutdown();
    ENGINE_INFO("test_file_center: ok");
    mint_test_shutdown_memory();
    return 0;
}
