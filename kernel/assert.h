#pragma once

#include "types.h"

/* Static assertions are already a keyword for C23, no need to implement the macro here. */

NORETURN void _AssertFailed(const char*, const char*, const char*);

#ifdef NDEBUG
    #define ASSERT(x) (void)0
#else
    #define ASSERT(x) ((void) ((x)) || _AssertFailed(#x, __LINE__, __FILE__));

#endif