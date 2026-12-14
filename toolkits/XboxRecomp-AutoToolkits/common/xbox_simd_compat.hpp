#pragma once
#include <cstdint>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
using XboxVec128 = __m128;
inline XboxVec128 xbox_vadd_f32(XboxVec128 a, XboxVec128 b) { return _mm_add_ps(a, b); }
inline XboxVec128 xbox_vmul_f32(XboxVec128 a, XboxVec128 b) { return _mm_mul_ps(a, b); }
inline XboxVec128 xbox_vzero() { return _mm_setzero_ps(); }
#elif defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
using XboxVec128 = float32x4_t;
inline XboxVec128 xbox_vadd_f32(XboxVec128 a, XboxVec128 b) { return vaddq_f32(a, b); }
inline XboxVec128 xbox_vmul_f32(XboxVec128 a, XboxVec128 b) { return vmulq_f32(a, b); }
inline XboxVec128 xbox_vzero() { return vdupq_n_f32(0.0f); }
#else
struct XboxVec128 { float f[4]{}; };
inline XboxVec128 xbox_vadd_f32(XboxVec128 a, XboxVec128 b) { return {{a.f[0]+b.f[0], a.f[1]+b.f[1], a.f[2]+b.f[2], a.f[3]+b.f[3]}}; }
inline XboxVec128 xbox_vmul_f32(XboxVec128 a, XboxVec128 b) { return {{a.f[0]*b.f[0], a.f[1]*b.f[1], a.f[2]*b.f[2], a.f[3]*b.f[3]}}; }
inline XboxVec128 xbox_vzero() { return {}; }
#endif
