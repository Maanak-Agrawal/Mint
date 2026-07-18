#include"mint_test.h"
#include"math/vec2.h"
#include"math/mat3.h"
#include<math.h>

static b8 f32_near(f32 a, f32 b)
{
    return fabsf(a - b) < 0.0001f;
}

static void test_vec2(void)
{
    Vec2 a = vec2(3.0f, 4.0f);
    Vec2 b = vec2(1.0f, 2.0f);

    Vec2 sum = vec2_add(a, b);
    ENGINE_ASSERT(f32_near(sum.x, 4.0f) && f32_near(sum.y, 6.0f), "vec2_add");

    Vec2 diff = vec2_sub(a, b);
    ENGINE_ASSERT(f32_near(diff.x, 2.0f) && f32_near(diff.y, 2.0f), "vec2_sub");

    Vec2 prod = vec2_mul(a, b);
    ENGINE_ASSERT(f32_near(prod.x, 3.0f) && f32_near(prod.y, 8.0f), "vec2_mul");

    Vec2 scaled = vec2_scale(a, 0.5f);
    ENGINE_ASSERT(f32_near(scaled.x, 1.5f) && f32_near(scaled.y, 2.0f), "vec2_scale");

    ENGINE_ASSERT(f32_near(vec2_dot(a, b), 11.0f), "vec2_dot");
    ENGINE_ASSERT(f32_near(vec2_lensq(a), 25.0f), "vec2_lensq");
    ENGINE_ASSERT(f32_near(vec2_len(a), 5.0f), "vec2_len");

    Vec2 n = vec2_norm(a);
    ENGINE_ASSERT(f32_near(n.x, 0.6f) && f32_near(n.y, 0.8f), "vec2_norm");

    Vec2 z = vec2_norm(vec2(0, 0));
    ENGINE_ASSERT(f32_near(z.x, 0.0f) && f32_near(z.y, 0.0f), "vec2_norm zero");
}

static void test_mat3(void)
{
    Mat3 id = mat3_identity();
    ENGINE_ASSERT(f32_near(id.data[0], 1.0f), "mat3_identity [0]");
    ENGINE_ASSERT(f32_near(id.data[1], 0.0f), "mat3_identity [1]");
    ENGINE_ASSERT(f32_near(id.data[2], 0.0f), "mat3_identity [2]");
    ENGINE_ASSERT(f32_near(id.data[3], 0.0f), "mat3_identity [3]");
    ENGINE_ASSERT(f32_near(id.data[4], 1.0f), "mat3_identity [4]");
    ENGINE_ASSERT(f32_near(id.data[5], 0.0f), "mat3_identity [5]");
    ENGINE_ASSERT(f32_near(id.data[6], 0.0f), "mat3_identity [6]");
    ENGINE_ASSERT(f32_near(id.data[7], 0.0f), "mat3_identity [7]");
    ENGINE_ASSERT(f32_near(id.data[8], 1.0f), "mat3_identity [8]");

    Mat3 m = mat3_from_values(
        1, 2, 3,
        4, 5, 6,
        7, 8, 9
    );
    ENGINE_ASSERT(f32_near(m.data[0], 1.0f) && f32_near(m.data[8], 9.0f), "mat3_from_values");
}

int main(void)
{
    mint_test_boot();

    test_vec2();
    test_mat3();

    ENGINE_INFO("test_math: ok");
    mint_test_shutdown();
    return 0;
}
