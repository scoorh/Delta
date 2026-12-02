#include <core/types.h>


namespace math::vector4
{
    vector4_t zero()
    {
        return {
            .sse = _mm_setzero_ps()
        };
    }


    f32 dot(const vector4_t &a, const vector4_t &b)
    {
        f32 result;
        _mm_store_ss(&result, _mm_dp_ps(a.sse, b.sse, 0xFF));
        return result;
    }


    vector4_t cross(const vector4_t &a, const vector4_t &b)
    {
        const auto a_yzx = _mm_shuffle_ps(a.sse, a.sse, _MM_SHUFFLE(3, 0, 2, 1));
        const auto b_yzx = _mm_shuffle_ps(b.sse, b.sse, _MM_SHUFFLE(3, 0, 2, 1));
        __m128 c = _mm_sub_ps(_mm_mul_ps(a.sse, b_yzx), _mm_mul_ps(a_yzx, b.sse));
        __m128 r = _mm_shuffle_ps(c, c, _MM_SHUFFLE(3, 0, 2, 1));
        return {
            .sse = _mm_blend_ps(r, _mm_setzero_ps(), 0x8)
        };
    }


    vector4_t normalize(const vector4_t &a)
    {
        const __m128 length_squared = _mm_dp_ps(a.sse, a.sse, 0xFF);
        assert(math::is_finite(_mm_cvtss_f32(length_squared)) && _mm_cvtss_f32(length_squared) > 0.0f);
        return {
            .sse = _mm_div_ps(a.sse, _mm_sqrt_ps(length_squared))
        };
    }


    vector4_t add(const vector4_t &a, const vector4_t &b)
    {
        return {
            .sse = _mm_add_ps(a.sse, b.sse)
        };
    }


    vector4_t add(const vector4_t &a, const f32 v)
    {
        return {
            .sse = _mm_add_ps(a.sse, _mm_set1_ps(v))
        };
    }


    vector4_t subtract(const vector4_t &a, const vector4_t &b)
    {
        return {
            .sse = _mm_sub_ps(a.sse, b.sse)
        };
    }


    vector4_t subtract(const vector4_t &a, const f32 v)
    {
        return {
            .sse = _mm_sub_ps(a.sse, _mm_set1_ps(v))
        };
    }


    vector4_t multiply(const vector4_t &a, const vector4_t &b)
    {
        return {
            .sse = _mm_mul_ps(a.sse, b.sse)
        };
    }


    vector4_t multiply(const vector4_t &a, const f32 v)
    {
        return {
            .sse = _mm_mul_ps(a.sse, _mm_set1_ps(v))
        };
    }
}


namespace math
{
    vector4_t operator+(const vector4_t &a, const vector4_t &b)
    {
        return vector4::add(a, b);
    }


    vector4_t operator+(const vector4_t &a, const f32 b)
    {
        return vector4::add(a, b);
    }


    vector4_t operator+(const f32 a, const vector4_t &b)
    {
        return vector4::add(b, a);
    }


    vector4_t &operator+=(vector4_t &a, const vector4_t &b)
    {
        a = a + b;
        return a;
    }


    vector4_t &operator+=(vector4_t &a, const f32 b)
    {
        a = a + b;
        return a;
    }


    vector4_t operator-(const vector4_t &a, const vector4_t &b)
    {
        return vector4::subtract(a, b);
    }


    vector4_t operator-(const vector4_t &a, const f32 b)
    {
        return vector4::subtract(a, b);
    }


    vector4_t operator-(const f32 a, const vector4_t &b)
    {
        return {
            .sse = _mm_sub_ps(_mm_set1_ps(a), b.sse)
        };
    }


    vector4_t &operator-=(vector4_t &a, const vector4_t &b)
    {
        a = a - b;
        return a;
    }


    vector4_t &operator-=(vector4_t &a, const f32 b)
    {
        a = a - b;
        return a;
    }


    vector4_t operator*(const vector4_t &a, const vector4_t &b)
    {
        return vector4::multiply(a, b);
    }


    vector4_t operator*(const vector4_t &a, const f32 b)
    {
        return vector4::multiply(a, b);
    }


    vector4_t operator*(const f32 a, const vector4_t &b)
    {
        return vector4::multiply(b, a);
    }


    vector4_t &operator*=(vector4_t &a, const vector4_t &b)
    {
        a = a * b;
        return a;
    }


    vector4_t &operator*=(vector4_t &a, const f32 b)
    {
        a = a * b;
        return a;
    }
}
