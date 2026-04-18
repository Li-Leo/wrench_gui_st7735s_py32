#ifndef MULTI_TIMER_H
#define MULTI_TIMER_H

#include <stdint.h>

/* 定义定时器结构体 */
typedef struct multi_timer {
    uint32_t deadline;                // 到期时间
    uint32_t period;                  // 周期（0 表示单次定时器）
    void (*callback)(struct multi_timer *timer, void *user_data); // 定时器回调
    void *user_data;                   // 用户数据
    struct multi_timer *next;           // 链表指针
} multi_timer_t;

/* 定义时钟函数类型 */
typedef uint32_t (*platform_ticks_func_t)(void);
typedef void (*multi_timer_callback_t) (multi_timer_t *, void *);

/* API 函数 */
int multi_timer_install(platform_ticks_func_t ticks_func);
int multi_timer_start_once(multi_timer_t *timer, uint32_t timeout, void (*callback)(multi_timer_t *, void *), void *user_data);
int multi_timer_start_periodic(multi_timer_t *timer, uint32_t interval, void (*callback)(multi_timer_t *, void *), void *user_data);
int multi_timer_stop(multi_timer_t *timer);
int multi_timer_yield(void);

#endif /* MULTI_TIMER_H */
