#pragma once

#include "stdint.h"

// TODO(xiu): put these in the build system eventually
#define ALLOCATION_TRACKING
#define ENABLE_I18N

#ifdef DEBUG
#define ENVIRONMENT_DEBUG
#define when_debug(...) __VA_ARGS__
#define when_debug_else(debug_code, release_code) debug_code
#else
#define ENVIRONMENT_RELEASE
#define when_debug(...)
#define when_debug_else(debug_code, release_code) release_code
#endif

#if defined(PLATFORM_WIN)
#define FLUX_EXPORT extern "C" __declspec(dllexport)
#define FLUX_IMPORT extern "C" __declspec(dllimport)
#define FLUX_HIDDEN
#elif defined(PLATFORM_NIX)
#define FLUX_EXPORT extern "C" __attribute__((visibility("default")))
#define FLUX_IMPORT extern "C" __attribute__((visibility("default")))
#define FLUX_HIDDEN __attribute__((visibility("hidden")))
#else
#define FLUX_EXPORT extern "C"
#define FLUX_IMPORT extern "C"
#define FLUX_HIDDEN
#endif

#ifdef ALLOCATION_TRACKING
#define when_allocation_tracking(...) __VA_ARGS__
#define when_allocation_tracking_else(debug_code, release_code) debug_code
#else
#define when_allocation_tracking(...)
#define when_allocation_tracking_else(debug_code, release_code) release_code
#endif

#define kb(SIZE) 1024 * (SIZE)
#define mb(SIZE) 1024 * 1024 * (SIZE)
#define gb(SIZE) 1024 * 1024 * 1024 * (SIZE)

#define PERSISTENT_STORAGE_MEMORY mb(64)
#define TEMPORARY_STORAGE_MEMORY mb(8)
#define FRAME_STORAGE_MEMORY kb(64)

using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;
using isize = intptr_t;

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using usize = uintptr_t;

using f32 = float;
using f64 = double;

#define i8_max 127
#define i8_min (-128)
#define i16_max 32767
#define i16_min (-32768)
#define i32_max 2147483647
#define i32_min (-2147483648)
#define i64_max 9223372036854775807LL
#define i64_min (-9223372036854775808LL)
#define isize_max 9223372036854775807LL
#define isize_min (-9223372036854775808LL)

#define u8_max 0xFF
#define u16_max 0xFFFF
#define u32_max 0xFFFF'FFFF
#define u64_max 0xFFFF'FFFF'FFFF'FFFF
#define usize_max 0xFFFF'FFFF'FFFF'FFFF

#define f32_max 3.40282347e+38f
#define f32_min (-3.40282347e+38f)
#define f32_epsilon 1.19209290e-07f

#define f64_max 1.7976931348623157e+308
#define f64_min (-1.7976931348623157e+308)
#define f64_epsilon 2.2204460492503131e-16

struct version {
    u16 major = 0;
    u16 minor = 0;
    u16 patch = 0;
    u16 _padding = 0;

    constexpr version() : major(0), minor(0), patch(0), _padding(0) {
    }

    constexpr version(u16 major, u16 minor, u16 patch) : major(major), minor(minor), patch(patch), _padding(0) {
    }

    constexpr bool operator==(version other) const {
        return major == other.major && minor == other.minor && patch == other.patch;
    }

    constexpr bool operator!=(version other) const {
        return major != other.major || minor != other.minor || patch != other.patch;
    }

    constexpr bool is_compatible_with(version required) const {
        return major == required.major &&
               (minor > required.minor || (minor == required.minor && patch > required.patch));
    }
};
