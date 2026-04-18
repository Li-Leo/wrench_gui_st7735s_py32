#ifndef _RING_BUFFER_H
#define _RING_BUFFER_H

/**
 * ring_buffer.h - Generic ring buffer (circular buffer) module
 * Thread-safe design (if used with interrupts, protect read/write)
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#define RING_BUFFER_DEF(name, size) \
    uint8_t name##_data[size]; \
    struct ring_buffer name = { \
        .data = name##_data, \
        .size = size, \
        .head = 0, \
        .tail = 0 \
    }

typedef struct ring_buffer {
    uint8_t *data;     // data buffer
    size_t size;       // size of buffer (in bytes)
    size_t head;       // write position
    size_t tail;       // read position
} ring_buffer_t;

static inline void ring_buffer_init(ring_buffer_t *rb, uint8_t *buffer, size_t size) {
    rb->data = buffer;
    rb->size = size;
    rb->head = 0;
    rb->tail = 0;
}

static inline size_t ring_buffer_available_read(const ring_buffer_t *rb) {
    return (rb->head >= rb->tail) ? (rb->head - rb->tail) : (rb->size - rb->tail + rb->head);
}

static inline size_t ring_buffer_available_write(const ring_buffer_t *rb) {
    return rb->size - ring_buffer_available_read(rb) - 1;
}

static inline void ring_buffer_clear(ring_buffer_t *rb) {
    rb->head = rb->tail = 0;
}

static inline bool ring_buffer_is_empty(const ring_buffer_t *rb) {
    return rb->head == rb->tail;
}

static inline bool ring_buffer_is_full(const ring_buffer_t *rb) {
    return ((rb->head + 1) % rb->size) == rb->tail;
}

static inline size_t ring_buffer_write(ring_buffer_t *rb, const void *buf, size_t len) {
    if (!rb || !buf || len == 0)
        return 0;

    const uint8_t *src = (const uint8_t *)buf;
    size_t available = ring_buffer_available_write(rb);
    len = (len < available) ? len : available;

    size_t first_chunk = (len < rb->size - rb->head) ? len : (rb->size - rb->head);
    memcpy(&rb->data[rb->head], src, first_chunk);
    size_t second_chunk = len - first_chunk;
    if (second_chunk > 0)
        memcpy(&rb->data[0], src + first_chunk, second_chunk);

    rb->head = (rb->head + len) % rb->size;
    return len;
}

static inline size_t ring_buffer_read(ring_buffer_t *rb, void *buf, size_t len) {
    if (!rb || !buf || len == 0)
        return 0;

    uint8_t *dst = (uint8_t *)buf;
    size_t available = ring_buffer_available_read(rb);
    len = (len < available) ? len : available;

    size_t first_chunk = (len < rb->size - rb->tail) ? len : (rb->size - rb->tail);
    memcpy(dst, &rb->data[rb->tail], first_chunk);
    size_t second_chunk = len - first_chunk;
    if (second_chunk > 0)
        memcpy(dst + first_chunk, &rb->data[0], second_chunk);

    rb->tail = (rb->tail + len) % rb->size;
    return len;
}

static inline size_t ring_buffer_read_from(const ring_buffer_t *rb, void *buf, uint32_t start_pos, size_t len) {
    if (!rb || !buf || start_pos >= rb->size || len == 0) {
        return 0;
    }

    uint8_t *dst = (uint8_t *)buf;
    size_t first_chunk = (len < rb->size - start_pos) ? len : (rb->size - start_pos);
    memcpy(dst, &rb->data[start_pos], first_chunk);
    
    size_t second_chunk = len - first_chunk;
    if (second_chunk > 0) {
        memcpy(dst + first_chunk, &rb->data[0], second_chunk);
    }
    
    return len;
}

static inline size_t ring_buffer_peek(const ring_buffer_t *rb, void *buf, size_t len) {
    if (!rb || !buf || len == 0)
        return 0;

    uint8_t *dst = (uint8_t *)buf;
    size_t available = ring_buffer_available_read(rb);
    len = (len < available) ? len : available;

    size_t first_chunk = (len < rb->size - rb->tail) ? len : (rb->size - rb->tail);
    memcpy(dst, &rb->data[rb->tail], first_chunk);
    size_t second_chunk = len - first_chunk;
    if (second_chunk > 0)
        memcpy(dst + first_chunk, &rb->data[0], second_chunk);

    return len;
}


// 查找指定字节序列（从当前tail位置开始）
//static inline int ring_buffer_find(const ring_buffer_t *rb, const uint8_t *target, size_t target_len, uint32_t *found_pos) {
//    if (!rb || !target || target_len == 0 || target_len > ring_buffer_available_read(rb)) {
//        return -1;
//    }
//
//    size_t available = ring_buffer_available_read(rb);
//    uint8_t temp[target_len];
//    
//    for (size_t i = 0; i <= available - target_len; i++) {
//        ring_buffer_peek(rb, temp, target_len);
//        if (memcmp(temp, target, target_len) == 0) {
//            *found_pos = (rb->tail + i) % rb->size;
//            return 0;
//        }
//    }
//    return -1;
//}

// 从指定位置开始查找单个字符
static inline int ring_buffer_find_from(const ring_buffer_t *rb, uint8_t target, uint32_t start_pos, uint32_t *found_pos) {
    if (!rb || start_pos >= rb->size) {
        return -1;
    }

    size_t available = ring_buffer_available_read(rb);
    for (size_t i = 0; i < available; i++) {
        size_t pos = (start_pos + i) % rb->size;
        if (rb->data[pos] == target) {
            *found_pos = pos;
            return 0;
        }
    }
    return -1;
}

// 跳过指定字节数（从tail开始）
static inline void ring_buffer_skip(ring_buffer_t *rb, size_t len) {
    if (!rb || len == 0) return;
    
    size_t available = ring_buffer_available_read(rb);
    len = (len > available) ? available : len;
    rb->tail = (rb->tail + len) % rb->size;
}

#endif

