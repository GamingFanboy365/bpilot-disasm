#ifndef VOXEL_UTIL_H
#define VOXEL_UTIL_H

#include "types.h"

extern s32 strlen_w(const u8 *s, u32 flags);
extern u8 *strcpy_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags);
extern void strcat_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags);
extern void str_format(u8 *out, const u8 *fmt, ...);
extern void format_time(u8 *dst, s32 frames, s32 len);
extern s32 rand(s32 n);
extern s32 rand_range(s32 lo, s32 hi);
extern s32 angle_turn_dir(s32 from, s32 to);
extern s32 angle8_diff(s32 a, s32 b);
extern s32 sqrt_abs(s32 x);
extern s32 vec3_dot(const s32 *a, const s32 *b);
extern u32 vec2_length_approx(s32 x, s32 y);
extern void sin_cos_lerp(s32 angle, s32 *sin, s32 *cos);

#endif
