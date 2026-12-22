#include "mic_sleep_log.h"
#include <inttypes.h>
#include <stdio.h>
#include <sys/time.h>
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs.h"

#define TAG "sleep_diag"
static mic_diag_t history[MIC_HISTORY];
static uint32_t latest;
static bool ready;

// ESP-IDF keeps wall time across deep sleep. Sample before BLE time sync,
// subtracting startup time so the estimate excludes most of the next boot.
static int64_t wall_ms(void)
{
    struct timeval tv;
    if (gettimeofday(&tv, NULL) != 0) return -1;
    return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static const char *key(unsigned slot)
{
    static const char *keys[MIC_HISTORY] = {
        "v1_0", "v1_1", "v1_2", "v1_3", "v1_4", "v1_5", "v1_6", "v1_7"
    };
    return keys[slot];
}

static void save(void)
{
    unsigned slot = latest % MIC_HISTORY;
    nvs_handle_t h;
    esp_err_t e = nvs_open("mic_sleep", NVS_READWRITE, &h);
    if (e == ESP_OK) {
        e = nvs_set_blob(h, key(slot), &history[slot], sizeof(mic_diag_t));
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    if (e != ESP_OK) ESP_LOGE(TAG, "save failed: %s", esp_err_to_name(e));
}

void mic_diag_dump(void)
{
    if (!ready) return;
    ESP_LOGI(TAG, "attempts=%" PRIu32 " confirmed=%" PRIu32 " reset=%d",
             latest, history[latest % MIC_HISTORY].confirmed_count, (int)esp_reset_reason());
    for (uint32_t i = 0; i < MIC_HISTORY && i < latest; ++i) {
        const mic_diag_t *r = &history[(latest - i) % MIC_HISTORY];
        if (r->seq != latest - i) continue;
        ESP_LOGI(TAG, "#%" PRIu32 " reason=%u stage=%u up_s=%" PRIu32
                 " soc=%d mv=%d usb=%u gpio=%d errors=0x%x reset=%u wake=0x%" PRIx32
                 " deep=%u elapsed_ms=%" PRId64,
                 r->seq, r->reason, r->stage, r->uptime_s, r->soc, r->mv, r->usb,
                 r->gpio, r->errors, r->reset, r->wake_mask, r->confirmed, r->elapsed_ms);
    }
}

void mic_diag_boot(uint32_t wake_mask)
{
    int64_t boot_ms = wall_ms() - esp_timer_get_time() / 1000;
    nvs_handle_t h;
    esp_err_t e = nvs_open("mic_sleep", NVS_READWRITE, &h);
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "open failed: %s", esp_err_to_name(e));
        return;
    }
    for (unsigned i = 0; i < MIC_HISTORY; ++i) {
        size_t len = sizeof(mic_diag_t);
        mic_diag_t r = {0};
        e = nvs_get_blob(h, key(i), &r, &len);
        if (e == ESP_ERR_NVS_NOT_FOUND) continue;
        if (e != ESP_OK || len != sizeof(r) || !r.seq || r.seq % MIC_HISTORY != i) {
            ESP_LOGW(TAG, "invalid slot %u", i);
            continue;
        }
        history[i] = r;
        if (r.seq > latest) latest = r.seq;
    }
    nvs_close(h);
    ready = true;
    esp_reset_reason_t reset = esp_reset_reason();
    if (mic_diag_finish(&history[latest % MIC_HISTORY], reset, wake_mask,
                        reset == ESP_RST_DEEPSLEEP, boot_ms)) save();
    mic_diag_dump();
}

// After boot only the power task accesses the ring. Never write on polling.
void mic_diag_begin(mic_sleep_reason_t reason, int soc, int mv, bool usb)
{
    if (!ready || latest == UINT32_MAX) return;
    uint32_t count = history[latest % MIC_HISTORY].confirmed_count;
    ++latest;
    history[latest % MIC_HISTORY] = (mic_diag_t){
        .seq = latest, .uptime_s = esp_timer_get_time() / 1000000,
        .reason = reason, .soc = soc, .mv = mv, .usb = usb, .gpio = -1,
        .confirmed_count = count, .elapsed_ms = -1, .stage = DIAG_PREPARE,
    };
    save();
}

void mic_diag_stage(mic_diag_stage_t stage, int gpio, uint8_t errors)
{
    if (!ready || !latest) return;
    mic_diag_t *r = &history[latest % MIC_HISTORY];
    r->stage = stage;
    r->gpio = gpio;
    r->errors = errors;
    r->start_ms = wall_ms();
    save();
    ESP_LOGI(TAG, "attempt=%" PRIu32 " stage=%d gpio=%d errors=0x%x", latest, stage, gpio, errors);
}
