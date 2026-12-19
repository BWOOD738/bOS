#pragma once

#if defined (__x86_64__)
    #include <stdint.h>
    #include <stddef.h>
    
    typedef unsigned char byte;

#endif

/* Only using gcc compiler for now so this shouldnt need a specific compiler def 
   E.g we dont need #define __PACKED pragma pack
*/
/* This should be put in a file like compiler.h */
#define __PACKED __attribute__((__packed__)) 

#define bool int
#define true 1
#define false 0
