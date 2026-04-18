#include "main.h"

#include "multi_timer.h"
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

/* 定时器链表头 */
static multi_timer_t *timer_list = NULL;

/* 获取当前时间的函数 */
static platform_ticks_func_t platform_ticks_func = NULL;

/* 安装时钟函数 */
int multi_timer_install(platform_ticks_func_t ticks_func)
{
    if (!ticks_func) {
        return -1;  // 失败，ticks_func 不能为空
    }
    platform_ticks_func = ticks_func;
    return 0;
}

/* 在链表中插入定时器（内部函数） */
static void multi_timer_insert(multi_timer_t *timer)
{
    multi_timer_t **next_timer = &timer_list;
    while (*next_timer && (*next_timer)->deadline < timer->deadline) {
        next_timer = &(*next_timer)->next;
    }
    timer->next = *next_timer;
    *next_timer = timer;
}

/* 从链表中移除定时器（内部函数） */
static int multi_timer_remove(multi_timer_t *timer)
{
    multi_timer_t **next_timer = &timer_list;
    while (*next_timer) {
        if (*next_timer == timer) {
            *next_timer = timer->next;
            timer->next = NULL;  // 清空 next，防止悬挂指针
            return 1;  // 成功删除
        }
        next_timer = &(*next_timer)->next;
    }
    return 0;  // 失败，定时器不在链表中
}

/* 启动单次定时器 */
int multi_timer_start_once(multi_timer_t *timer, uint32_t timeout, multi_timer_callback_t callback, void *user_data)
{
    if (!timer || !callback || !platform_ticks_func) {
        return -1;
    }

    multi_timer_remove(timer);  // 确保不会重复插入

    timer->deadline = platform_ticks_func() + timeout;
    timer->callback = callback;
    timer->user_data = user_data;
    timer->period = 0;  // 单次定时器

    multi_timer_insert(timer);
    return 0;
}

/* 启动周期性定时器 */
int multi_timer_start_periodic(multi_timer_t *timer, uint32_t interval, multi_timer_callback_t callback, void *user_data)
{
    if (!timer || !callback || !platform_ticks_func) {
        return -1;
    }

    multi_timer_remove(timer);  // 确保不会重复插入

    timer->deadline = platform_ticks_func() + interval;
    timer->callback = callback;
    timer->user_data = user_data;
    timer->period = interval;  // 设置周期

    multi_timer_insert(timer);
    return 0;
}

/* 停止定时器 */
int multi_timer_stop(multi_timer_t *timer)
{
    if (!timer) {
        return -1;
    }
    return multi_timer_remove(timer);
}

/* 处理到期的定时器 */
int multi_timer_yield(void)
{
    if (!platform_ticks_func) {
        return -1;
    }
    uint32_t now = platform_ticks_func();
    while (timer_list) {
        multi_timer_t *entry = timer_list;

        if (now < entry->deadline) {
            return (int)(entry->deadline - now);  // 返回下一个超时的剩余时间
        }

        /* 从链表中移除已到期的定时器 */
        timer_list = entry->next;

        /* 执行回调 */
        if (entry->callback) {
            entry->callback(entry, entry->user_data);
        }

        /* 如果是周期性定时器，重新启动 */
        if (entry->period > 0) {
            entry->deadline = now + entry->period;
            multi_timer_insert(entry);
        }
    }

    return 0;
}
