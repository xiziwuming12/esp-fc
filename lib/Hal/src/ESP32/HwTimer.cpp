#if defined(ESP32)

#include "Hal/HwTimer.hpp"
#if defined(ESP32S31)
#include <driver/gptimer.h>
#else
#include <driver/timer.h>
#endif
#include <esp_attr.h>
#include <soc/soc_caps.h>

namespace Hal {

#if defined(ESP32S31)
static constexpr uint8_t S31_HWTIMER_MAX = 4;
struct S31HwTimerCtx { HwTimer::Callback cb; void* arg; };
static gptimer_handle_t s_hwtimer[S31_HWTIMER_MAX] = {};
static S31HwTimerCtx s_hwtimer_ctx[S31_HWTIMER_MAX] = {};

static bool IRAM_ATTR s31HwTimerCb(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* arg)
{
  auto* ctx = static_cast<S31HwTimerCtx*>(arg);
  return ctx->cb(ctx->arg);
}
#endif

#if !defined(ESP32S31)
static inline timer_group_t timerGroup(uint8_t id)
{
  return static_cast<timer_group_t>(id / SOC_TIMER_GROUP_TIMERS_PER_GROUP);
}

static inline timer_idx_t timerIdx(uint8_t id)
{
  return static_cast<timer_idx_t>(id % SOC_TIMER_GROUP_TIMERS_PER_GROUP);
}
#endif

bool HwTimer::begin(uint32_t intervalUs, Callback callback, void* arg)
{
  if (_running || !callback || !intervalUs) return false;
#if defined(ESP32S31)
  if (_id >= S31_HWTIMER_MAX) return false;
#else
  if (_id >= SOC_TIMER_GROUP_TOTAL_TIMERS) return false;
#endif

  _callback = callback;
  _arg = arg;
  _interval = intervalUs;

#if defined(ESP32S31)
  gptimer_handle_t h = nullptr;
  gptimer_config_t config = {};
  config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  config.direction = GPTIMER_COUNT_UP;
  config.resolution_hz = 1000000UL;
  if (gptimer_new_timer(&config, &h) != ESP_OK) return false;
  gptimer_event_callbacks_t cbs = {};
  cbs.on_alarm = s31HwTimerCb;
  s_hwtimer_ctx[_id] = { callback, arg };
  gptimer_register_event_callbacks(h, &cbs, &s_hwtimer_ctx[_id]);
  gptimer_enable(h);
  gptimer_alarm_config_t alarm = {};
  alarm.alarm_count = intervalUs;
  alarm.reload_count = 0;
  alarm.flags.auto_reload_on_alarm = 1;
  if (gptimer_set_alarm_action(h, &alarm) != ESP_OK || gptimer_start(h) != ESP_OK)
  {
    gptimer_disable(h);
    gptimer_del_timer(h);
    return false;
  }
  s_hwtimer[_id] = h;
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
  if (timer_init(group, idx, &config) != ESP_OK) return false;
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
  if (!_running) return;

#if defined(ESP32S31)
  gptimer_handle_t h = s_hwtimer[_id];
  if (h)
  {
    gptimer_stop(h);
    gptimer_disable(h);
    gptimer_del_timer(h);
    s_hwtimer[_id] = nullptr;
  }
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
