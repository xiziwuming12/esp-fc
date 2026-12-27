// SPDX-License-Identifier: MIT
#if defined(ESP32)

#include "hal/hw_timer.hpp"
#include "hal/esp32_caps.hpp"
#if defined(ESPFC_ESP32_IDF6)
#include <driver/gptimer.h>
#else
#include <driver/timer.h>
#endif
#include <esp_attr.h>
#include <soc/soc_caps.h>

namespace Hal {

#if defined(ESPFC_ESP32_IDF6)
static constexpr uint8_t HWTIMER_MAX = 4;

struct HwTimerContext
{
    HwTimer::Callback callback;
    void *arg;
};

static gptimer_handle_t s_hwtimer[HWTIMER_MAX] = {};
static HwTimerContext s_hwtimerContext[HWTIMER_MAX] = {};

static bool IRAM_ATTR hwTimerCallback(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *arg)
{
    auto *context = static_cast<HwTimerContext *>(arg);
    return context->callback(context->arg);
}

static bool hwTimerBegin(uint8_t id, uint32_t intervalUs, HwTimer::Callback callback, void *arg)
{
    gptimer_handle_t handle = nullptr;
    gptimer_config_t config = {};
    config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
    config.direction = GPTIMER_COUNT_UP;
    config.resolution_hz = 1000000UL;
    if (gptimer_new_timer(&config, &handle) != ESP_OK) {
        return false;
    }

    s_hwtimerContext[id] = {callback, arg};
    gptimer_event_callbacks_t callbacks = {};
    callbacks.on_alarm = hwTimerCallback;
    gptimer_register_event_callbacks(handle, &callbacks, &s_hwtimerContext[id]);
    gptimer_enable(handle);

    gptimer_alarm_config_t alarm = {};
    alarm.alarm_count = intervalUs;
    alarm.reload_count = 0;
    alarm.flags.auto_reload_on_alarm = 1;
    if (gptimer_set_alarm_action(handle, &alarm) != ESP_OK || gptimer_start(handle) != ESP_OK) {
        gptimer_disable(handle);
        gptimer_del_timer(handle);
        return false;
    }

    s_hwtimer[id] = handle;
    return true;
}

static void hwTimerEnd(uint8_t id)
{
    gptimer_handle_t handle = s_hwtimer[id];
    if (!handle) {
        return;
    }

    gptimer_stop(handle);
    gptimer_disable(handle);
    gptimer_del_timer(handle);
    s_hwtimer[id] = nullptr;
}
#endif

#if !defined(ESPFC_ESP32_IDF6)
static inline timer_group_t timerGroup(uint8_t id)
{
    return static_cast<timer_group_t>(id / SOC_TIMER_GROUP_TIMERS_PER_GROUP);
}

static inline timer_idx_t timerIdx(uint8_t id)
{
    return static_cast<timer_idx_t>(id % SOC_TIMER_GROUP_TIMERS_PER_GROUP);
}
#endif

bool HwTimer::begin(uint32_t intervalUs, Callback callback, void *arg)
{
    if (_running || !callback || !intervalUs) {
        return false;
    }
#if defined(ESPFC_ESP32_IDF6)
    if (_id >= HWTIMER_MAX) {
        return false;
    }
#else
    if (_id >= SOC_TIMER_GROUP_TOTAL_TIMERS) {
        return false;
    }
#endif

    _callback = callback;
    _arg = arg;
    _interval = intervalUs;

#if defined(ESPFC_ESP32_IDF6)
    if (!hwTimerBegin(_id, intervalUs, callback, arg)) {
        return false;
    }
#else
    const timer_group_t group = timerGroup(_id);
    const timer_idx_t idx = timerIdx(_id);

    timer_config_t config = {
        .alarm_en = TIMER_ALARM_EN,
        .counter_en = TIMER_PAUSE,
        .intr_type = TIMER_INTR_LEVEL,
        .counter_dir = TIMER_COUNT_UP,
        .auto_reload = TIMER_AUTORELOAD_EN,
        .divider = 80, // 1MHz tick from 80MHz APB clock
    };
    if (timer_init(group, idx, &config) != ESP_OK) {
        return false;
    }
    timer_set_counter_value(group, idx, 0);
    timer_set_alarm_value(group, idx, _interval);
    timer_isr_callback_add(group, idx, _callback, _arg, ESP_INTR_FLAG_IRAM);
    timer_enable_intr(group, idx);
    timer_start(group, idx);
#endif

    _running = true;
    return true;
}

void HwTimer::end()
{
    if (!_running) {
        return;
    }

#if defined(ESPFC_ESP32_IDF6)
    hwTimerEnd(_id);
#else
    const timer_group_t group = timerGroup(_id);
    const timer_idx_t idx = timerIdx(_id);

    timer_pause(group, idx);
    timer_disable_intr(group, idx);
    timer_isr_callback_remove(group, idx);
    timer_deinit(group, idx);
#endif

    _running = false;
}

} // namespace Hal

#endif
