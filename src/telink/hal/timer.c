#include "hal/timer.h"
#pragma pack(push, 1)
#include "tl_common.h"
#pragma pack(pop)
#include <stdint.h>

static uint32_t g_last_ticks = 0;
static uint32_t g_rem_ticks  = 0;
static uint32_t g_millis     = 0;
static uint8_t  g_inited     = 0;

uint32_t hal_millis() {
    uint32_t now = clock_time();

    if (!g_inited) {
        g_last_ticks = now;
        g_inited     = 1;
        return 0;
    }

    uint32_t delta = now - g_last_ticks;

    g_last_ticks = now;

    uint32_t ms = delta / CLOCK_16M_SYS_TIMER_CLK_1MS;

    g_rem_ticks += delta - ms * CLOCK_16M_SYS_TIMER_CLK_1MS;
    if (g_rem_ticks >= CLOCK_16M_SYS_TIMER_CLK_1MS) {
        g_rem_ticks -= CLOCK_16M_SYS_TIMER_CLK_1MS;
        ms++;
    }
    g_millis += ms;
    return g_millis;
}
