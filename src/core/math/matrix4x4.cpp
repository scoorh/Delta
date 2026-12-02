#include <core/types.h>


namespace math::matrix4x4
{
    matrix4x4_t zero()
    {
        matrix4x4_t m;
        const __m256 zero = _mm256_setzero_ps();
        _mm256_storeu_ps(&m.array[0], zero);
        _mm256_storeu_ps(&m.array[8], zero);
        return m;
    }


    matrix4x4_t identity()
    {
        matrix4x4_t m = zero();
        m._00 = 1.0f;
        m._11 = 1.0f;
        m._22 = 1.0f;
        m._33 = 1.0f;
        return m;
    }


    matrix4x4_t translation(const f32 x, const f32 y, const f32 z)
    {
        matrix4x4_t m = identity();
        m.columns[3].x = x;
        m.columns[3].y = y;
        m.columns[3].z = z;
        return m;
    }


    matrix4x4_t scaling(const f32 uniform_s)
    {
        assert(math::is_finite(uniform_s) && uniform_s > 0.0f);
        matrix4x4_t m = zero();
        m._00 = uniform_s;
        m._11 = uniform_s;
        m._22 = uniform_s;
        m._33 = 1.0;
        return m;
    }


    matrix4x4_t rotation(const quaternion_t &q)
    {
        assert(math::abs(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z - 1.0f) <= 16.0f * math::epsilon);
        const f32 x2 = q.x + q.x;
        const f32 y2 = q.y + q.y;
        const f32 z2 = q.z + q.z;
        const f32 xx = q.x * x2;
        const f32 yy = q.y * y2;
        const f32 zz = q.z * z2;
        const f32 xy = q.x * y2;
        const f32 xz = q.x * z2;
        const f32 yz = q.y * z2;
        const f32 wx = q.w * x2;
        const f32 wy = q.w * y2;
        const f32 wz = q.w * z2;
        matrix4x4_t m = identity();
        m.columns[0].x = 1.0f - (yy + zz);
        m.columns[0].y = xy + wz;
        m.columns[0].z = xz - wy;
        m.columns[1].x = xy - wz;
        m.columns[1].y = 1.0f - (xx + zz);
        m.columns[1].z = yz + wx;
        m.columns[2].x = xz + wy;
        m.columns[2].y = yz - wx;
        m.columns[2].z = 1.0f - (xx + yy);
        return m;
    }


    matrix4x4_t world_transform(const f32 tx, const f32 ty, const f32 tz, const f32 uniform_s, const quaternion_t &q)
    {
        assert(math::is_finite(uniform_s) && uniform_s > 0.0f);
        matrix4x4_t m = rotation(q);
        m.columns[0].x *= uniform_s;
        m.columns[0].y *= uniform_s;
        m.columns[0].z *= uniform_s;
        m.columns[1].x *= uniform_s;
        m.columns[1].y *= uniform_s;
        m.columns[1].z *= uniform_s;
        m.columns[2].x *= uniform_s;
        m.columns[2].y *= uniform_s;
        m.columns[2].z *= uniform_s;
        m.columns[3].x = tx;
        m.columns[3].y = ty;
        m.columns[3].z = tz;
        return m;
    }


    matrix4x4_t perspective(const f32 aspect_ratio, const f32 field_of_view, const f32 near_z)
    {
        assert(math::is_finite(aspect_ratio) && aspect_ratio > 0.0f);
        assert(field_of_view > 0.0f && field_of_view < math::pi);
        assert(math::is_finite(near_z) && near_z > 0.0f);
        const float tanhfov = math::tan(field_of_view * 0.5f);
        const float f = 1.0f / tanhfov;
        matrix4x4_t m = identity();
        m.array[0] = f / aspect_ratio;
        m.array[5] = -f;
        m.array[10] = 0.0f;
        m.array[11] = 1.0f;
        m.array[14] = near_z;
        m.array[15] = 0.0f;
        return m;
    }


    matrix4x4_t inverse_perspective(const f32 aspect_ratio, const f32 field_of_view, const f32 near_z)
    {
        assert(math::is_finite(aspect_ratio) && aspect_ratio > 0.0f);
        assert(field_of_view > 0.0f && field_of_view < math::pi);
        assert(math::is_finite(near_z) && near_z > 0.0f);
        const float tanhfov = math::tan(field_of_view * 0.5f);
        matrix4x4_t m = identity();
        m.array[0] = aspect_ratio * tanhfov;
        m.array[5] = -tanhfov;
        m.array[10] = 0.0f;
        m.array[11] = 1.0f / near_z;
        m.array[14] = 1.0f;
        m.array[15] = 0.0f;
        return m;
    }


    matrix4x4_t look_at(const f32 ex, const f32 ey, const f32 ez, const f32 tx, const f32 ty, const f32 tz, const f32 ux, const f32 uy, const f32 uz)
    {
        const vector4_t eye = {{ex, ey, ez, 0.0f}};
        const vector4_t up_hint = {{ux, uy, uz, 0.0f}};
        const vector4_t forward = vector4::normalize({{tx - ex, ty - ey, tz - ez, 0.0f}});
        const vector4_t right = vector4::normalize(vector4::cross(up_hint, forward));
        const vector4_t up = vector4::cross(forward, right);

        matrix4x4_t m = identity();
        m.array[0] = right.x;
        m.array[1] = up.x;
        m.array[2] = forward.x;
        m.array[4] = right.y;
        m.array[5] = up.y;
        m.array[6] = forward.y;
        m.array[8] = right.z;
        m.array[9] = up.z;
        m.array[10] = forward.z;
        m.array[12] = -vector4::dot(right, eye);
        m.array[13] = -vector4::dot(up, eye);
        m.array[14] = -vector4::dot(forward, eye);
        return m;
    }


    matrix4x4_t look_at(const vector4_t &from, const quaternion_t &q)
    {
        return look_at(from.x, from.y, from.z, q);
    }


    matrix4x4_t look_at(const f32 ex, const f32 ey, const f32 ez, const quaternion_t &q)
    {
        assert(math::abs(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z - 1.0f) <= 16.0f * math::epsilon);
        const f32 x = -q.x;
        const f32 y = -q.y;
        const f32 z = -q.z;
        const f32 w = q.w;
        const f32 xx = x * x;
        const f32 yy = y * y;
        const f32 zz = z * z;
        const f32 xy = x * y;
        const f32 xz = x * z;
        const f32 yz = y * z;
        const f32 wx = w * x;
        const f32 wy = w * y;
        const f32 wz = w * z;
        matrix4x4_t m = identity();
        m.array[0] = 1.0f - 2.0f * (yy + zz);
        m.array[1] = 2.0f * (xy + wz);
        m.array[2] = 2.0f * (xz - wy);
        m.array[4] = 2.0f * (xy - wz);
        m.array[5] = 1.0f - 2.0f * (xx + zz);
        m.array[6] = 2.0f * (yz + wx);
        m.array[8] = 2.0f * (xz + wy);
        m.array[9] = 2.0f * (yz - wx);
        m.array[10] = 1.0f - 2.0f * (xx + yy);
        m.array[12] = -(m.array[0] * ex + m.array[4] * ey + m.array[8] * ez);
        m.array[13] = -(m.array[1] * ex + m.array[5] * ey + m.array[9] * ez);
        m.array[14] = -(m.array[2] * ex + m.array[6] * ey + m.array[10] * ez);
        m.array[15] = 1.0f;
        return m;
    }


    matrix4x4_t multiply(const matrix4x4_t &a, const matrix4x4_t &b)
    {
        matrix4x4_t m;

        for (u32 c = 0; c < 4; ++c)
            m.columns[c] = a * b.columns[c];

        return m;
    }
}


namespace math
{
    matrix4x4_t operator+(const matrix4x4_t &a, const matrix4x4_t &b)
    {
        matrix4x4_t m;
        for (u32 c = 0; c < 4; ++c)
            m.columns[c].sse = _mm_add_ps(a.columns[c].sse, b.columns[c].sse);
        return m;
    }


    matrix4x4_t &operator+=(matrix4x4_t &a, const matrix4x4_t &b)
    {
        a = a + b;
        return a;
    }


    matrix4x4_t operator-(const matrix4x4_t &a, const matrix4x4_t &b)
    {
        matrix4x4_t m;
        for (u32 c = 0; c < 4; ++c)
            m.columns[c].sse = _mm_sub_ps(a.columns[c].sse, b.columns[c].sse);
        return m;
    }


    matrix4x4_t &operator-=(matrix4x4_t &a, const matrix4x4_t &b)
    {
        a = a - b;
        return a;
    }


    matrix4x4_t operator*(const matrix4x4_t &a, const matrix4x4_t &b)
    {
        return matrix4x4::multiply(a, b);
    }


    vector4_t operator*(const matrix4x4_t &a, const vector4_t &b)
    {
        const __m128 r0 = _mm_mul_ps(_mm_set1_ps(b.x), a.columns[0].sse);
        const __m128 r1 = _mm_mul_ps(_mm_set1_ps(b.y), a.columns[1].sse);
        const __m128 r2 = _mm_mul_ps(_mm_set1_ps(b.z), a.columns[2].sse);
        const __m128 r3 = _mm_mul_ps(_mm_set1_ps(b.w), a.columns[3].sse);
        return {
            .sse = _mm_add_ps(_mm_add_ps(r0, r1), _mm_add_ps(r2, r3))
        };
    }


    matrix4x4_t operator*(const matrix4x4_t &a, const f32 b)
    {
        matrix4x4_t m;
        const __m128 scale = _mm_set1_ps(b);
        for (u32 c = 0; c < 4; ++c)
            m.columns[c].sse = _mm_mul_ps(a.columns[c].sse, scale);
        return m;
    }


    matrix4x4_t operator*(const f32 a, const matrix4x4_t &b)
    {
        return b * a;
    }


    matrix4x4_t &operator*=(matrix4x4_t &a, const matrix4x4_t &b)
    {
        a = a * b;
        return a;
    }


    matrix4x4_t &operator*=(matrix4x4_t &a, const f32 b)
    {
        a = a * b;
        return a;
    }
}
