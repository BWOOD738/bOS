#pragma once

#include "types.h"
#include "kernel/attributes.h"

/* Static assertions are already a keyword for C23, no need to implement the macro here. */

NORETURN void AssertFailed(const char*, const char*, int);

#ifdef NDEBUG
    #define ASSERT(x) (void)0
#else
    #define ASSERT(x) ((x) ? (void)0 : AssertFailed(#x, __FILE__, __LINE__))

#endif