// SPDX-License-Identifier: Apache-2.0

#include "decision_feedback.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include "bsp/esp_mosaico.h"
#include "esp_codec_dev.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

typedef enum {
    FEEDBACK_CLICK,
    FEEDBACK_SPIN,
    FEEDBACK_TICK,
    FEEDBACK_TOCK,
    FEEDBACK_RESULT,
    FEEDBACK_GO,
} feedback_event_t;
static QueueHandle_t s_queue;
static esp_codec_dev_handle_t s_speaker;
static bool s_motor_ready;
static int16_t s_ding_samples[1440];
/* 40 ms gives each tooth a weighty wooden-and-brass body, while remaining
 * short enough that the compact landing cadence never smears into a tone. */
static int16_t s_tick_samples[640];
/* Keep the old-clock voice independent from UI button clicks. */
static int16_t s_clock_samples[960];

extern const uint8_t gogogo_departure_pcm_start[]
    asm("_binary_gogogo_departure_pcm_start");
extern const uint8_t gogogo_departure_pcm_end[]
    asm("_binary_gogogo_departure_pcm_end");

/* Speaker level lives in nvs/device_prefs/volume. Missing or out of 0–100
 * becomes 80 and is written back. This is not a vibe_prefs key. */
static int load_output_volume(void)
{
    nvs_handle_t handle;
    uint32_t volume = 80;
    if (nvs_open_from_partition("nvs", "device_prefs", NVS_READWRITE, &handle) != ESP_OK) {
        return 80;
    }
    uint32_t stored = 0;
    const esp_err_t err = nvs_get_u32(handle, "volume", &stored);
    if (err != ESP_OK || stored > 100) {
        volume = 80;
        if (nvs_set_u32(handle, "volume", volume) == ESP_OK) {
            (void)nvs_commit(handle);
        }
    } else {
        volume = stored;
    }
    nvs_close(handle);
    return (int)volume;
}

static void play_ding(void)
{
    if (!s_speaker) return;
    for (unsigned i = 0; i < 1440; ++i) {
        const float frequency = 660.0f + 420.0f * (float)i / 1440.0f;
        s_ding_samples[i] = (int16_t)(sinf(6.2831853f * frequency * (float)i / 16000.0f) * 5200.0f);
    }
    (void)esp_codec_dev_write(s_speaker, s_ding_samples, sizeof(s_ding_samples));
}

/* These intentionally use a longer, stronger onset than the final ding: the
 * small desk speaker renders the tick/tock clearly even in a normal room.
 * Playback stays on the feedback task, away from rendering and touch. */
static void play_short_tone(float frequency, float amplitude)
{
    if (!s_speaker) return;
    for (unsigned i = 0; i < sizeof(s_tick_samples) / sizeof(s_tick_samples[0]); ++i) {
        const float onset = i < 64U ? (float)i / 64.0f : 1.0f;
        const float tail = 1.0f - (float)i /
            (float)(sizeof(s_tick_samples) / sizeof(s_tick_samples[0]));
        const float envelope = onset * tail * tail;
        s_tick_samples[i] = (int16_t)(sinf(6.2831853f * frequency *
            (float)i / 16000.0f) * envelope * amplitude);
    }
    (void)esp_codec_dev_write(s_speaker, s_tick_samples, sizeof(s_tick_samples));
}

static void play_tick(bool low_tone)
{
    if (!s_speaker) return;

    /* Old wall-clock tick-tock: a low, dry pair of differently weighted
     * escapement teeth. There are no bright metal partials here on purpose;
     * the short contact pulse settles into a warm wooden/mechanical body. */
    const float base = low_tone ? 690.0f : 980.0f;
    for (unsigned i = 0; i < sizeof(s_clock_samples) / sizeof(s_clock_samples[0]); ++i) {
        const float t = (float)i / 16000.0f;
        const float onset = i < 18U ? (float)i / 18.0f : 1.0f;
        const float envelope = onset * expf(-t * 52.0f);
        const float body = 0.68f * sinf(6.2831853f * base * t) +
                           0.24f * sinf(6.2831853f * base * 1.51f * t) +
                           0.08f * sinf(6.2831853f * base * 0.56f * t);
        s_clock_samples[i] = (int16_t)(body * envelope * 9800.0f);
    }
    (void)esp_codec_dev_write(s_speaker, s_clock_samples, sizeof(s_clock_samples));
}

static void play_click(void)
{
    play_short_tone(1840.0f, 4800.0f);
}

/* This clip is a 16 kHz signed-16-bit mono PCM asset supplied by the user.
 * It is embedded at link time, so confirmation playback is filesystem-free. */
static void play_go(void)
{
    if (!s_speaker) return;
    const size_t bytes = (size_t)(gogogo_departure_pcm_end -
                                  gogogo_departure_pcm_start);
    /* esp_codec_dev_write does not mutate its playback buffer, although its
     * legacy signature lacks const. The embedded PCM remains read-only. */
    (void)esp_codec_dev_write(s_speaker, (void *)gogogo_departure_pcm_start,
                              bytes);
}

static void feedback_task(void *arg)
{
    (void)arg;
    feedback_event_t event;
    while (xQueueReceive(s_queue, &event, portMAX_DELAY) == pdTRUE) {
        const bool motor_event = event == FEEDBACK_SPIN || event == FEEDBACK_RESULT;
        const TickType_t duration = pdMS_TO_TICKS(
            event == FEEDBACK_SPIN ? 35 : event == FEEDBACK_RESULT ? 55 : 40);
        if (motor_event && s_motor_ready) {
            (void)bsp_motor_set_strength(event == FEEDBACK_SPIN ? 38 : 68);
        }
        if (event == FEEDBACK_CLICK) play_click();
        else if (event == FEEDBACK_TICK) play_tick(false);
        else if (event == FEEDBACK_TOCK) play_tick(true);
        else if (event == FEEDBACK_GO) play_go();
        if (event == FEEDBACK_RESULT) play_ding();
        vTaskDelay(duration);
        if (motor_event && s_motor_ready) (void)bsp_motor_set(false);
    }
}

void decision_feedback_init(void)
{
    if (s_queue) return;
    const int volume = load_output_volume();
    s_motor_ready = bsp_motor_init() == ESP_OK;
    if (s_motor_ready) (void)bsp_motor_set(false);
    s_speaker = bsp_audio_codec_speaker_init();
    if (s_speaker) {
        esp_codec_dev_sample_info_t info = {.sample_rate = 16000, .bits_per_sample = 16, .channel = 1};
        if (esp_codec_dev_open(s_speaker, &info) != ESP_CODEC_DEV_OK) s_speaker = NULL;
        /* Leave ample headroom for the short, dense clock voice while making
         * it comfortably audible in a normal room. */
        else (void)esp_codec_dev_set_out_vol(s_speaker, volume);
    }
    s_queue = xQueueCreate(10, sizeof(feedback_event_t));
    if (s_queue) (void)xTaskCreate(feedback_task, "decision_fx", 3072, NULL, 4, NULL);
}
void decision_feedback_spin(void) { const feedback_event_t e = FEEDBACK_SPIN; if (s_queue) (void)xQueueSend(s_queue, &e, 0); }
void decision_feedback_click(void) { const feedback_event_t e = FEEDBACK_CLICK; if (s_queue) (void)xQueueSend(s_queue, &e, 0); }
void decision_feedback_tick(bool low_tone)
{
    const feedback_event_t e = low_tone ? FEEDBACK_TOCK : FEEDBACK_TICK;
    if (s_queue) (void)xQueueSend(s_queue, &e, 0);
}
void decision_feedback_result(void) { const feedback_event_t e = FEEDBACK_RESULT; if (s_queue) (void)xQueueSend(s_queue, &e, 0); }
void decision_feedback_go(void) { const feedback_event_t e = FEEDBACK_GO; if (s_queue) (void)xQueueSend(s_queue, &e, 0); }
