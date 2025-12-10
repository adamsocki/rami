#ifndef LOG_H
#define LOG_H

#include <stdio.h>

// Debug Logging Macros
#define LOG_ERROR(...) do { fprintf(stderr, "[ERROR] " __VA_ARGS__); fprintf(stderr, "\n"); } while(0)

#ifdef DEBUG_INPUT
    #define LOG_INPUT(...) do { printf("[INPUT] " __VA_ARGS__); printf("\n"); } while(0)
#else
    #define LOG_INPUT(...) ((void)0)
#endif

#ifdef DEBUG_SYSTEM
    #define LOG_SYSTEM(...) do { printf("[SYSTEM] " __VA_ARGS__); fflush(stdout); } while(0)
#else
    #define LOG_SYSTEM(...) ((void)0)
#endif

#ifdef DEBUG_TEST
    #define LOG_TEST(...) do { printf("[TEST] " __VA_ARGS__); printf("\n"); } while(0)
#else
    #define LOG_TEST(...) ((void)0)
#endif

#endif
