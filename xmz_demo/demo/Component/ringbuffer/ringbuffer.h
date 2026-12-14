/*
 * ringbuffer.h - Adapted for standard C/Keil environment
 */

#ifndef __RINGBUFFER_H__
#define __RINGBUFFER_H__

#include <stdint.h> // For uint8_t, int16_t
#include <stddef.h> // For size_t, NULL
#include <string.h> // For memcpy
#include <assert.h> // For assert
#include "bsp_system.h"

// Define types used in the original RT-Thread code
typedef uint8_t     rt_uint8_t;
typedef int16_t     rt_int16_t;
typedef size_t      rt_size_t;
// Add other types if needed, e.g., typedef int base_t;

// Define macros used in the original RT-Thread code
// RT_NULL maps to standard C NULL
#define RT_NULL             NULL

// RT_ASSERT maps to standard C assert
// Note: assert is usually removed in release builds. Consider
// defining a custom assert if needed for release builds.
// If you want to disable asserts completely, uncomment the line below:
// #define RT_ASSERT(EX)       ((void)0)
//#define RT_ASSERT(EX)       assert(EX)
// 添加这行，定义 RT_ASSERT 为空宏
#define RT_ASSERT(EX)       ((void)0)

// Define RT_ALIGN_SIZE based on your target architecture (e.g., 4 for 32-bit ARM)
#define RT_ALIGN_SIZE       4
#define RT_ALIGN_DOWN(size, align)  ((size) & ~((align) - 1))

// Define rt_inline for function inlining
// [GCC port] 注意：C99/C11 下裸 inline 的定义不产出外部符号。若函数体在本文件、声明在头文件，
//            GCC 链接会报 undefined reference（Keil/armclang 会额外产出一份实体，所以以前不报）。
//            凡是跨 .c 使用的函数，不要用 rt_inline，用普通函数原型。
#define rt_inline           inline

// Define RT_USING_HEAP if you intend to use the create/destroy functions
// Make sure your Keil project settings enable heap usage and link the standard malloc/free
#ifdef RT_USING_HEAP
#include <stdlib.h> // For malloc, free
#define rt_malloc           malloc
#define rt_free             free
#endif


// Ring buffer status definitions
enum rt_ringbuffer_state
{
    RT_RINGBUFFER_EMPTY,
    RT_RINGBUFFER_FULL,
    RT_RINGBUFFER_HALFFULL,
};

// Ring buffer structure definition
struct rt_ringbuffer
{
    uint8_t *buffer_ptr;
   uint16_t buffer_size;
   uint16_t read_index;
    uint16_t write_index;
    uint8_t  read_mirror : 1;
    uint8_t  write_mirror : 1;
};

// Function declarations
void rt_ringbuffer_init(struct rt_ringbuffer *rb, rt_uint8_t *pool, rt_int16_t size);
rt_size_t rt_ringbuffer_put(struct rt_ringbuffer *rb, const rt_uint8_t *ptr, uint16_t length);
rt_size_t rt_ringbuffer_put_force(struct rt_ringbuffer *rb, const rt_uint8_t *ptr, uint16_t length);
rt_size_t rt_ringbuffer_get(struct rt_ringbuffer *rb, rt_uint8_t *ptr, uint16_t length);
rt_size_t rt_ringbuffer_peek(struct rt_ringbuffer *rb, rt_uint8_t **ptr);
rt_size_t rt_ringbuffer_putchar(struct rt_ringbuffer *rb, const rt_uint8_t ch);
rt_size_t rt_ringbuffer_putchar_force(struct rt_ringbuffer *rb, const rt_uint8_t ch);
rt_size_t rt_ringbuffer_getchar(struct rt_ringbuffer *rb, rt_uint8_t *ch);
rt_size_t rt_ringbuffer_data_len(struct rt_ringbuffer *rb);
void rt_ringbuffer_reset(struct rt_ringbuffer *rb);

#ifdef RT_USING_HEAP
struct rt_ringbuffer *rt_ringbuffer_create(rt_uint16_t size);
void rt_ringbuffer_destroy(struct rt_ringbuffer *rb);
#endif

// Helper function (usually inline) - Declared here, defined in .c
// [GCC port] 去掉 rt_inline，原因见上方说明
rt_size_t rt_ringbuffer_space_len(struct rt_ringbuffer *rb);

#endif /* __RINGBUFFER_H__ */
