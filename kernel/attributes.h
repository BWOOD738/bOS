#pragma once

#if defined (__GNUC__) || (__clang__)

#define PACKED __attribute__((__packed__)) 

#if __STDC_VERSION__ >= 201112L
#define NORETURN __attribute__((__noreturn__))
#else
#define NORETURN
#endif

#define FORCEINLINE static inline __attribute__((__always_inline__))

#endif