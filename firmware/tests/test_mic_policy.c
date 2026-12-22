// tests/test_mic_policy.c —— 亮屏 / 息屏 / 深睡策略的 host 测试。
#include "mic_policy.h"
#include "mic_battery.h"
#include "mic_sleep_log.h"

#include <assert.h>
#include <stdio.h>

#define S(x) ((int64_t)(x) * 1000)
#define MIN(x) ((int64_t)(x) * 60 * 1000)

static mic_settings_t set;

static mic_power_out_t eval(mic_power_in_t in)
{
    mic_power_out_t out;
    mic_policy_eval(&set, &in, &out);
    return out;
}

static mic_power_in_t base(int64_t now)
{
    mic_power_in_t in = {
        .now_ms = now, .last_wake_ms = 0, .last_active_ms = 0, .link_change_ms = 0,
        .connected = true, .recording = false, .usb_powered = false, .hold_awake = false,
        .battery_soc = 80,
    };
    return in;
}

static void test_settings(void)
{
    mic_settings_default(&set);
    assert(set.screen_on_s == 15 && set.disc_sleep_min == 5 && set.idle_sleep_min == 30);
    mic_settings_t bad = { .screen_on_s = 7, .disc_sleep_min = 0, .idle_sleep_min = 200 };
    mic_settings_sanitize(&bad);
    assert(bad.screen_on_s == 15 && bad.disc_sleep_min == 5 && bad.idle_sleep_min == 30);
    mic_settings_t never = { .screen_on_s = 60, .disc_sleep_min = 30, .idle_sleep_min = 0 };
    mic_settings_sanitize(&never);
    assert(never.screen_on_s == 60 && never.disc_sleep_min == 30 && never.idle_sleep_min == 0);
    // 循环
    assert(mic_settings_next_screen_on(15) == 30 && mic_settings_next_screen_on(60) == 15);
    assert(mic_settings_next_disc_sleep(30) == 3);
    assert(mic_settings_next_idle_sleep(60) == 0 && mic_settings_next_idle_sleep(0) == 15);
    assert(mic_settings_next_idle_sleep(99) == 15);
}

static void test_screen(void)
{
    mic_settings_default(&set);
    assert(eval(base(S(14))).screen == MIC_SCREEN_ON);
    assert(eval(base(S(15))).screen == MIC_SCREEN_DIM);
    assert(eval(base(S(15 + MIC_DIM_S) - 1)).screen == MIC_SCREEN_DIM);
    assert(eval(base(S(15 + MIC_DIM_S))).screen == MIC_SCREEN_OFF);
    mic_power_in_t in = base(S(100));
    in.last_wake_ms = S(95);
    assert(eval(in).screen == MIC_SCREEN_ON);
    in = base(S(500));
    in.hold_awake = true;                                // 等待配对确认:常亮
    assert(eval(in).screen == MIC_SCREEN_ON);
    for (int timeout = 15; timeout <= 60; timeout *= 2) {
        set.screen_on_s = timeout;
        in = base(S(timeout));
        in.recording = true;
        assert(eval(in).screen == MIC_SCREEN_ON);
        in.now_ms = MIN(60);
        assert(eval(in).screen == MIC_SCREEN_ON);
        in.usb_powered = true;
        assert(eval(in).screen == MIC_SCREEN_ON);
        in.recording = false;
        in.last_wake_ms = in.now_ms;
        in.now_ms += S(timeout) - 1;
        assert(eval(in).screen == MIC_SCREEN_ON);
        in.now_ms++;
        assert(eval(in).screen == MIC_SCREEN_DIM);
        in.now_ms += S(MIC_DIM_S);
        assert(eval(in).screen == MIC_SCREEN_OFF);
    }
    set.screen_on_s = 60;
    assert(eval(base(S(59))).screen == MIC_SCREEN_ON);
}

static void test_sleep(void)
{
    mic_settings_default(&set);
    // 已连接空闲:30 分钟
    mic_power_in_t in = base(MIN(30) - S(1));
    mic_power_out_t out = eval(in);
    assert(out.sleep == MIC_SLEEP_NONE && out.sleep_in_s == 1);
    in.now_ms = MIN(30);
    assert(eval(in).sleep == MIC_SLEEP_IDLE);
    // 活跃时间从最近一次使用或连接变化算起
    in.last_active_ms = MIN(10);
    assert(eval(in).sleep == MIC_SLEEP_NONE && eval(in).sleep_in_s == 600);
    in.last_active_ms = 0;
    in.link_change_ms = MIN(20);
    assert(eval(in).sleep == MIC_SLEEP_NONE);

    // 未连接:5 分钟
    in = base(MIN(5));
    in.connected = false;
    assert(eval(in).sleep == MIC_SLEEP_DISCONNECTED);
    in.link_change_ms = MIN(4);                          // 刚断开:从断开时刻重新计时
    assert(eval(in).sleep == MIC_SLEEP_NONE && eval(in).sleep_in_s == 240);

    // 收音中 / USB 供电 / 等待配对:不睡
    in = base(MIN(100));
    in.recording = true;
    out = eval(in);
    assert(out.sleep == MIC_SLEEP_NONE && out.sleep_in_s == -1);
    in = base(MIN(100));
    in.usb_powered = true;
    assert(eval(in).sleep == MIC_SLEEP_NONE && eval(in).sleep_in_s == -1);
    in = base(MIN(100));
    in.hold_awake = true;
    assert(eval(in).sleep == MIC_SLEEP_NONE);

    // 空闲休眠"从不"
    set.idle_sleep_min = 0;
    in = base(MIN(1000));
    out = eval(in);
    assert(out.sleep == MIC_SLEEP_NONE && out.sleep_in_s == -1);
    in.connected = false;                                // 未连接仍按 disc_sleep_min
    assert(eval(in).sleep == MIC_SLEEP_DISCONNECTED);
}

static void test_battery(void)
{
    mic_settings_default(&set);
    mic_power_in_t in = base(S(1));
    in.battery_soc = MIC_CUTOFF_SOC;
    in.recording = true;                                 // 电量耗尽:收音中也要保护电池
    assert(eval(in).sleep == MIC_SLEEP_LOW_BATTERY);
    in.usb_powered = true;                               // 接着 USB:不睡
    assert(eval(in).sleep == MIC_SLEEP_NONE);
    in.usb_powered = false;
    in.battery_soc = MIC_CUTOFF_SOC + 1;
    assert(eval(in).sleep == MIC_SLEEP_NONE);
    in.battery_soc = -1;                                 // 读不到电量:不当作耗尽
    assert(eval(in).sleep == MIC_SLEEP_NONE);
}

static void test_sleep_history(void)
{
    mic_diag_t r = {0};
    assert(!mic_diag_finish(&r, 1, 0, false, 0));
    r = (mic_diag_t){ .seq = 8, .stage = DIAG_ARMED, .start_ms = 1234, .confirmed_count = 6 };
    assert(mic_diag_finish(&r, 8, 4, true, 41234));
    assert(r.confirmed && r.confirmed_count == 7 && r.elapsed_ms == 40000);
    assert(!mic_diag_finish(&r, 1, 0, false, 0));
    assert(r.reset == 8 && r.wake_mask == 4 && r.confirmed_count == 7);
    for (int stage = DIAG_PREPARE; stage <= DIAG_ARMED; ++stage) {
        r = (mic_diag_t){ .seq = 9, .stage = stage, .start_ms = 100 };
        assert(mic_diag_finish(&r, 3, 0, false, 200));
        assert(!r.confirmed && r.elapsed_ms == -1 && r.reset == 3);
    }
    r = (mic_diag_t){ .seq = 10, .stage = DIAG_ARMED, .start_ms = 200 };
    assert(mic_diag_finish(&r, 8, 4, true, 100));
    assert(r.confirmed && r.elapsed_ms == -1);
    r = (mic_diag_t){ .seq = 11, .stage = DIAG_ARMED, .start_ms = 100 };
    assert(mic_diag_finish(&r, 8, 4, true, 101));
    assert(r.confirmed && r.elapsed_ms == 1);
}

int main(void)
{
    assert(mic_return_allowed(true, true, false, true));
    assert(!mic_return_allowed(false, true, false, true));
    assert(!mic_return_allowed(true, false, false, true));
    assert(!mic_return_allowed(true, true, true, true));
    assert(!mic_return_allowed(true, true, false, false));
    assert(!mic_sleep_show_notice(MIC_SCREEN_OFF, MIC_SLEEP_DISCONNECTED));
    assert(!mic_sleep_show_notice(MIC_SCREEN_OFF, MIC_SLEEP_IDLE));
    assert(mic_sleep_show_notice(MIC_SCREEN_DIM, MIC_SLEEP_IDLE));
    assert(mic_sleep_show_notice(MIC_SCREEN_ON, MIC_SLEEP_DISCONNECTED));
    assert(mic_sleep_show_notice(MIC_SCREEN_OFF, MIC_SLEEP_MANUAL));
    assert(mic_sleep_show_notice(MIC_SCREEN_OFF, MIC_SLEEP_LOW_BATTERY));
    test_settings();
    test_screen();
    test_sleep();
    test_sleep_history();
    test_battery();
    mic_battery_t gauge = {0};
    mic_battery_sample(&gauge, 0, 5055, 500);
    assert(gauge.displayed == -1 && gauge.protection == -1);
    mic_battery_sample(&gauge, 99, 4174, 1000);
    assert(gauge.displayed == -1);
    mic_battery_sample(&gauge, 100, 4227, 1500);
    assert(gauge.displayed == 100);
    mic_battery_sample(&gauge, 0, 4100, 6000);
    assert(gauge.displayed == -1 && gauge.protection == 0);
    mic_battery_sample(&gauge, -1, -1, 6500);
    assert(gauge.displayed == -1);
    mic_battery_sample(&gauge, 2, 3250, 700);
    assert(gauge.protection == 2);
    mic_battery_sample(&gauge, 1, 3220, 1200);
    assert(gauge.displayed == 1 && gauge.protection == 1);
    puts("mic_policy tests: PASS");
    return 0;
}
