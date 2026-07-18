#include"mint_test.h"
#include"util/path.h"
#include<string.h>

static void test_path_basics(void)
{
    String_View empty = path_from_cstr("");
    ENGINE_ASSERT(path_is_empty(empty) == true, "path_is_empty");

    String_View abs = path_from_cstr("/usr/local");
    ENGINE_ASSERT(path_is_absolute(abs) == true, "path_is_absolute");
    ENGINE_ASSERT(path_is_relative(path_from_cstr("foo/bar")) == true, "path_is_relative");

    String_View file = path_from_cstr("/a/b/c.txt");
    ENGINE_ASSERT(string_view_equals(path_filename(file), string_view_from_cstr("c.txt")), "path_filename");
    ENGINE_ASSERT(string_view_equals(path_stem(file), string_view_from_cstr("c")), "path_stem");
    /* path_extension omits the leading '.' */
    ENGINE_ASSERT(string_view_equals(path_extension(file), string_view_from_cstr("txt")), "path_extension");
    ENGINE_ASSERT(path_has_extension(file) == true, "path_has_extension");
}

static void test_path_normalize_join(void)
{
    String n = path_normalize(path_from_cstr("a/./b/../c"));
    ENGINE_ASSERT(n.chars != NULL, "path_normalize");
    ENGINE_ASSERT(strcmp(n.chars, "a/c") == 0, "path_normalize result");
    string_destroy(&n);

    String joined = path_join_cstr("assets", "mesh.obj");
    ENGINE_ASSERT(joined.chars != NULL, "path_join_cstr");
    ENGINE_ASSERT(strcmp(joined.chars, "assets/mesh.obj") == 0, "path_join_cstr result");
    string_destroy(&joined);

    String resolved = path_resolve(path_from_cstr("/root"), path_from_cstr("x/../y"));
    ENGINE_ASSERT(resolved.chars != NULL, "path_resolve");
    ENGINE_ASSERT(strcmp(resolved.chars, "/root/y") == 0, "path_resolve result");
    string_destroy(&resolved);
}

static void test_path_keys_and_kind(void)
{
    String_View* key = path_intern_key(path_from_cstr("./foo/../bar.png"));
    ENGINE_ASSERT(key != NULL, "path_intern_key");
    String_View* again = path_intern_key(path_from_cstr("bar.png"));
    ENGINE_ASSERT(again != NULL, "path_intern_key again");
    ENGINE_ASSERT(key == again, "path_intern_key stable for same normalized path");

    ENGINE_ASSERT(path_guess_kind(path_from_cstr("a.png")) == PATH_KIND_IMAGE, "guess image");
    ENGINE_ASSERT(path_guess_kind(path_from_cstr("a.json")) == PATH_KIND_CONFIG, "guess config");
    ENGINE_ASSERT(path_guess_kind(path_from_cstr("a.glsl")) == PATH_KIND_SHADER, "guess shader");
    ENGINE_ASSERT(path_guess_kind(path_from_cstr("a.obj")) == PATH_KIND_MESH, "guess mesh");
    ENGINE_ASSERT(path_guess_kind(path_from_cstr("a.bin")) == PATH_KIND_UNKNOWN, "guess unknown");
}

int main(void)
{
    mint_test_boot_memory();

    test_path_basics();
    test_path_normalize_join();
    test_path_keys_and_kind();

    ENGINE_INFO("test_path: ok");
    mint_test_shutdown_memory();
    return 0;
}
