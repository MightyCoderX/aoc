#ifndef _COMMON_H
#define _COMMON_H

#define eprintf(fmt, ...) fprintf(stderr, fmt, ##__VA_ARGS__)
#define eprintln(fmt, ...) eprintf(fmt "\n", ##__VA_ARGS__)
#define PANIC(fmt, ...)                                                                            \
    do {                                                                                           \
        eprintln("PANIC: %s():%d: " fmt, __func__, __LINE__, ##__VA_ARGS__);                       \
        abort();                                                                                   \
    } while(0)

#ifndef RELEASE
#define DEBUG_PRINT(fmt, ...) eprintln(fmt, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)
#endif

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

// Common definitions & implementations here

#endif // _COMMON_H
