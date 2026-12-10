// SPDX-License-Identifier: Apache-2.0
// Shared GSP UI state machine for firmware and the PC sim_bridge backend.

#include "decision_ui.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "bundle_gsp.h"
#include "decision_data.h"
#include "decision_art.h"
#include "decision_feedback.h"
#include "decision_locale.h"

#define SLOT_COUNT       11U
#define TARGET_SLOT       7U
#define CARD_STEP         128
#define CARD_Y            158
/* Gold line: x=238, width=4; its geometric centre is scene x=240. */
#define SELECTION_CENTER_X 240
/* The track lives inside the viewport at scene x=24. Normal cards are 112 px
 * wide; the 128 px selected card is deliberately shifted to x=888 so its
 * left and right gaps to the fixed-step neighbours are both 8 px. */
#define TRACK_START_X     (SELECTION_CENTER_X - 24 - 56)
#define TRACK_FINAL_X     (SELECTION_CENTER_X - 24 - 64 - 888)
#define DRAW_TICK_MS      16U
/* Deliberately separated velocities: a fast opening, a two-card middle
 * passage, then a shorter, continuously visible final landing. */
#define DRAW_FAST_MS        390U
#define DRAW_MID_MS         650U
#define DRAW_FINAL_MS      1300U
#define DRAW_DURATION_MS   (DRAW_FAST_MS + DRAW_MID_MS + DRAW_FINAL_MS)
#define DRAW_FAST_PERCENT    60U
#define DRAW_MID_PERCENT     88U
/* One UI tick retains the landing frame without a human-visible pause. */
#define RESULT_HOLD_MS      1U

/* A compact escapement cadence: the gaps still grow with the visible
 * deceleration, but the landing now has more, closer mechanical ticks. */
static const uint16_t s_final_tick_at_ms[] = {
    0U, 105U, 220U, 345U, 485U, 640U, 815U, 1010U, 1215U
};

enum { SCENE_SPLASH, SCENE_HOME, SCENE_DRAW, SCENE_RESULT, SCENE_LANGUAGE };

static const char *tr(const char *zh, const char *en)
{
    return decision_locale_is_english() ? en : zh;
}

/* Saved lang is kept for the next screen, but every boot must ask again. */
static bool s_lang_picked;

static bool language_ready(void)
{
    const int lang = decision_locale_current();
    return s_lang_picked && (lang == 1 || lang == 2);
}

typedef struct {
    esp_gsp_handle_t ui;
    void *timer;
    esp_gsp_widget_t cards[SLOT_COUNT];
    esp_gsp_widget_t selection_line;
    decision_category_t category;
    const decision_list_t *list;
    size_t result_index;
    size_t cuisine_index;
    bool cuisine_stage;
    bool spinning;
    bool settling;
    bool final_motion_started;
    uint8_t final_tick_index;
    bool splash;
    bool draw_setup_pending;
    bool result_setup_pending;
    bool home_setup_pending;
    bool toast_visible;
    uint32_t elapsed_ms;
    uint32_t settle_elapsed_ms;
    uint32_t splash_elapsed_ms;
    uint32_t toast_elapsed_ms;
    int32_t track_x;
    uint32_t random_state;
    esp_gsp_err_t last_error;
} decision_ui_t;

static decision_ui_t s_ui;

static void remember(esp_gsp_err_t err)
{
    if (err != ESP_GSP_OK) s_ui.last_error = err;
}

static size_t random_index(size_t count)
{
    s_ui.random_state = s_ui.random_state * 1664525u + 1013904223u;
    return count ? (size_t)(s_ui.random_state % count) : 0U;
}

/* Cubic Hermite interpolation joins adjacent stages with identical velocity
 * at their shared boundary.  Values are total-track progress per millisecond,
 * which keeps the deliberate fast/mid/slow pacing without a visible gear
 * change between them. */
static float smooth_progress(float elapsed_ms, float duration_ms,
                             float from, float to,
                             float from_velocity, float to_velocity)
{
    const float t = elapsed_ms / duration_ms;
    const float t2 = t * t;
    const float t3 = t2 * t;
    const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    const float h10 = t3 - 2.0f * t2 + t;
    const float h01 = -2.0f * t3 + 3.0f * t2;
    const float h11 = t3 - t2;
    return h00 * from + h10 * duration_ms * from_velocity +
           h01 * to + h11 * duration_ms * to_velocity;
}

/* GSP centers a single label reliably, but a multi-line label's shorter line
 * is not independently centred by every renderer.  Split authored result
 * titles into one label per line so the card keeps equal 24 px side insets. */
static void split_result_title(const char *title, char first[24], char second[24])
{
    const char *split = strchr(title, '\n');
    if (split == NULL) {
        strncpy(first, title, 23);
        first[23] = '\0';
        second[0] = '\0';
        return;
    }
    size_t first_length = (size_t)(split - title);
    if (first_length > 23U) first_length = 23U;
    memcpy(first, title, first_length);
    first[first_length] = '\0';
    strncpy(second, split + 1, 23);
    second[23] = '\0';
}

#if !defined(DECISION_UI_PC_SIM)
static void set_static_card_visible(esp_gsp_handle_t ui, unsigned slot)
{
    switch (slot) {
    case 0:
        remember(gsp_draw_slot_0_set_visible(ui, true));
        break;
    case 1:
        remember(gsp_draw_slot_1_set_visible(ui, true));
        break;
    case 2:
        remember(gsp_draw_slot_2_set_visible(ui, true));
        break;
    case 3:
        remember(gsp_draw_slot_3_set_visible(ui, true));
        break;
    case 4:
        remember(gsp_draw_slot_4_set_visible(ui, true));
        break;
    case 5:
        remember(gsp_draw_slot_5_set_visible(ui, true));
        break;
    case 6:
        remember(gsp_draw_slot_6_set_visible(ui, true));
        break;
    case 7:
        remember(gsp_draw_slot_7_set_visible(ui, true));
        break;
    case 8:
        remember(gsp_draw_slot_8_set_visible(ui, true));
        break;
    case 9:
        remember(gsp_draw_slot_9_set_visible(ui, true));
        break;
    default:
        remember(gsp_draw_slot_10_set_visible(ui, true));
        break;
    }
}
static const char *utf8_advance(const char *text)
{
    const unsigned char lead = (unsigned char)*text;
    if ((lead & 0xF8U) == 0xF0U) return text + 4;
    if ((lead & 0xF0U) == 0xE0U) return text + 3;
    if ((lead & 0xE0U) == 0xC0U) return text + 2;
    return text + 1;
}

/* At the enlarged card font, four CJK glyphs are the reliable line width.
 * Existing authored line breaks are retained; unbroken long choices gain the
 * same two-line treatment instead of clipping at the right edge. */
static void split_card_title(const char *title, char first[24], char second[24])
{
    const char *split = strchr(title, '\n');
    if (!split) {
        split = title;
        for (unsigned glyphs = 0; glyphs < 4U && *split; ++glyphs) {
            split = utf8_advance(split);
        }
        if (!*split) split = NULL;
    }
    if (!split) {
        strncpy(first, title, 23);
        first[23] = '\0';
        second[0] = '\0';
        return;
    }
    size_t first_length = (size_t)(split - title);
    if (first_length > 23U) first_length = 23U;
    memcpy(first, title, first_length);
    first[first_length] = '\0';
    const char *second_start = *split == '\n' ? split + 1 : split;
    strncpy(second, second_start, 23);
    second[23] = '\0';
}

static void set_static_card_text(esp_gsp_handle_t ui, unsigned slot,
                                 const decision_item_t *item)
{
    char first[24];
    char second[24];
        split_card_title(decision_item_title(item), first, second);
    switch (slot) {
    case 0:
        remember(gsp_draw_slot_0_title_set_text(ui, first));
        remember(gsp_draw_slot_0_title_second_set_text(ui, second)); break;
    case 1:
        remember(gsp_draw_slot_1_title_set_text(ui, first));
        remember(gsp_draw_slot_1_title_second_set_text(ui, second)); break;
    case 2:
        remember(gsp_draw_slot_2_title_set_text(ui, first));
        remember(gsp_draw_slot_2_title_second_set_text(ui, second)); break;
    case 3:
        remember(gsp_draw_slot_3_title_set_text(ui, first));
        remember(gsp_draw_slot_3_title_second_set_text(ui, second)); break;
    case 4:
        remember(gsp_draw_slot_4_title_set_text(ui, first));
        remember(gsp_draw_slot_4_title_second_set_text(ui, second)); break;
    case 5:
        remember(gsp_draw_slot_5_title_set_text(ui, first));
        remember(gsp_draw_slot_5_title_second_set_text(ui, second)); break;
    case 6:
        remember(gsp_draw_slot_6_title_set_text(ui, first));
        remember(gsp_draw_slot_6_title_second_set_text(ui, second)); break;
    case 7:
        remember(gsp_draw_slot_7_title_set_text(ui, first));
        remember(gsp_draw_slot_7_title_second_set_text(ui, second)); break;
    case 8:
        remember(gsp_draw_slot_8_title_set_text(ui, first));
        remember(gsp_draw_slot_8_title_second_set_text(ui, second)); break;
    case 9:
        remember(gsp_draw_slot_9_title_set_text(ui, first));
        remember(gsp_draw_slot_9_title_second_set_text(ui, second)); break;
    default:
        remember(gsp_draw_slot_10_title_set_text(ui, first));
        remember(gsp_draw_slot_10_title_second_set_text(ui, second)); break;
    }

    const bool has_second_line = second[0] != '\0';
    switch (slot) {
    case 0: remember(gsp_draw_slot_0_title_second_set_visible(ui, has_second_line)); break;
    case 1: remember(gsp_draw_slot_1_title_second_set_visible(ui, has_second_line)); break;
    case 2: remember(gsp_draw_slot_2_title_second_set_visible(ui, has_second_line)); break;
    case 3: remember(gsp_draw_slot_3_title_second_set_visible(ui, has_second_line)); break;
    case 4: remember(gsp_draw_slot_4_title_second_set_visible(ui, has_second_line)); break;
    case 5: remember(gsp_draw_slot_5_title_second_set_visible(ui, has_second_line)); break;
    case 6: remember(gsp_draw_slot_6_title_second_set_visible(ui, has_second_line)); break;
    case 7: remember(gsp_draw_slot_7_title_second_set_visible(ui, has_second_line)); break;
    case 8: remember(gsp_draw_slot_8_title_second_set_visible(ui, has_second_line)); break;
    case 9: remember(gsp_draw_slot_9_title_second_set_visible(ui, has_second_line)); break;
    default: remember(gsp_draw_slot_10_title_second_set_visible(ui, has_second_line)); break;
    }
}

#endif

static void destroy_cards(esp_gsp_handle_t ui)
{
    if (s_ui.selection_line != ESP_GSP_WIDGET_NONE) {
        remember(esp_gsp_widget_destroy(ui, s_ui.selection_line));
        s_ui.selection_line = ESP_GSP_WIDGET_NONE;
    }
    for (unsigned i = 0; i < SLOT_COUNT; ++i) {
        if (s_ui.cards[i] != ESP_GSP_WIDGET_NONE) {
            remember(esp_gsp_widget_destroy(ui, s_ui.cards[i]));
            s_ui.cards[i] = ESP_GSP_WIDGET_NONE;
        }
    }
}

#if defined(DECISION_UI_PC_SIM)
static bool card_intersects_viewport(int32_t card_x)
{
    return card_x < 456 && card_x + 112 > 24;
}

/* Only the three-to-five cards near the viewport move each frame.  The other
 * cards remain instantiated, but need no bridge update until they approach
 * the selected window.  This keeps the PC simulator and the target render
 * queue smooth without reducing the 11-card candidate pool. */
static void move_cards(esp_gsp_handle_t ui, int32_t track_x, bool force_all)
{
    for (unsigned i = 0; i < SLOT_COUNT; ++i) {
        if (s_ui.cards[i] != ESP_GSP_WIDGET_NONE) {
            const int32_t old_x = s_ui.track_x + (int32_t)i * CARD_STEP;
            const int32_t new_x = track_x + (int32_t)i * CARD_STEP;
            if (!force_all && !card_intersects_viewport(old_x) &&
                !card_intersects_viewport(new_x)) {
                continue;
            }
            remember(esp_gsp_widget_set_position(
                ui, s_ui.cards[i], (int16_t)new_x, CARD_Y));
        }
    }
    s_ui.track_x = track_x;
}
#endif

static void show_home(esp_gsp_handle_t ui)
{
    if (!language_ready()) return;
    destroy_cards(ui);
    s_ui.spinning = false;
    s_ui.settling = false;
    s_ui.home_setup_pending = true;
    remember(esp_gsp_goto_scene(ui, SCENE_HOME, ESP_GSP_NO_TRANSITION));
}

static void setup_draw_scene(esp_gsp_handle_t ui);

/* The result is deliberately picked before any card moves. */
static void enter_draw(esp_gsp_handle_t ui)
{
    s_ui.result_index = random_index(s_ui.list->count);
    s_ui.spinning = false;
    s_ui.settling = false;
    s_ui.draw_setup_pending = true;
    destroy_cards(ui);
    remember(esp_gsp_goto_scene(ui, SCENE_DRAW, ESP_GSP_NO_TRANSITION));
}

/* GSP deliberately coalesces a request to enter the current scene.  When the
 * user returns from the food second level we are already on the draw scene,
 * so wait-for-scene-ready would never run.  Rebuild that scene in place
 * instead, keeping every control immediately responsive. */
static void restart_draw_in_place(esp_gsp_handle_t ui)
{
    s_ui.result_index = random_index(s_ui.list->count);
    s_ui.spinning = false;
    s_ui.settling = false;
    s_ui.draw_setup_pending = false;
    destroy_cards(ui);
    setup_draw_scene(ui);
}

static void setup_draw_scene(esp_gsp_handle_t ui)
{
    s_ui.draw_setup_pending = false;
    s_ui.elapsed_ms = 0;
    s_ui.track_x = TRACK_START_X;
    /* Each category has its own static illustrated backdrop.  Only one is
     * visible at a time; the carousel and selection line remain native GSP
     * objects above it. */
    remember(gsp_draw_bg_food_set_visible(ui, s_ui.category == DECISION_FOOD));
    remember(gsp_draw_bg_activity_set_visible(ui, s_ui.category == DECISION_ACTIVITY));
    remember(gsp_draw_bg_friends_set_visible(ui, s_ui.category == DECISION_FRIENDS));
    remember(gsp_draw_bg_home_set_visible(ui, s_ui.category == DECISION_HOME));
#if defined(DECISION_UI_PC_SIM)
    remember(gsp_draw_track_set_visible(ui, false));
    for (unsigned i = 0; i < SLOT_COUNT; ++i) {
        const size_t item_index = i == TARGET_SLOT ? s_ui.result_index :
            random_index(s_ui.list->count);
        const decision_item_t *item = &s_ui.list->items[item_index];
        s_ui.cards[i] = gsp_draw_decision_card_create(
            ui, (int16_t)(TRACK_START_X + (int32_t)i * CARD_STEP), CARD_Y);
        if (s_ui.cards[i] == ESP_GSP_WIDGET_NONE) {
            remember(ESP_GSP_ERR_NO_MEM);
            continue;
        }
        remember(esp_gsp_widget_text(ui, s_ui.cards[i], decision_item_title(item)));
    }
    /* Dynamic templates are painted after authored objects.  Create a second
     * selection line after the cards so the indicator is always on top. */
    s_ui.selection_line = gsp_draw_selection_line_create(ui, 238, 134);
    if (s_ui.selection_line == ESP_GSP_WIDGET_NONE) remember(ESP_GSP_ERR_NO_MEM);
#else
    /* The device moves this one static subtree on the render task.  No
     * application-side per-frame position traffic is generated. */
    remember(esp_gsp_component_set_position(ui, GSP_DRAW_OBJ_KEY_TRACK,
                                            TRACK_START_X, 0));
    /* Keep the predetermined target indistinguishable from every other card
     * until it has actually landed under the selection line. */
    remember(esp_gsp_component_set_color_rgb888(
        ui, GSP_DRAW_OBJ_KEY_SLOT_7, 0xE9E7F4));
    /* Clear only the art made visible by the preceding in-place draw. */
    remember(decision_art_reset_draw(ui));
    for (unsigned i = 0; i < SLOT_COUNT; ++i) {
        const size_t item_index = i == TARGET_SLOT ? s_ui.result_index :
            random_index(s_ui.list->count);
        const decision_item_t *item = &s_ui.list->items[item_index];
        set_static_card_text(ui, i, item);
        remember(decision_art_set_draw_card(
            ui, i, s_ui.category, s_ui.cuisine_stage, s_ui.cuisine_index,
            item_index));
        set_static_card_visible(ui, i);
    }
    remember(gsp_draw_track_set_visible(ui, true));
    /* The authored line is hidden in the scene so it cannot render below the
     * track during scene creation.  Reveal it only after the track and cards
     * are ready, making its first visible frame the correct topmost frame. */
    remember(gsp_draw_selection_line_top_set_visible(ui, true));
#endif
    remember(gsp_draw_question_set_text(ui, decision_list_question(s_ui.list)));
    remember(gsp_draw_draw_hint_set_text(ui, tr("准备好后，让命运推你一把。",
                                               "Ready? Let fate give you a push.")));
    remember(gsp_draw_start_label_set_text(ui, tr("开始抽取", "Start")));
    remember(gsp_draw_back_label_set_text(ui, tr("返回", "Back")));
    remember(gsp_draw_start_button_set_visible(ui, true));
    remember(gsp_draw_back_button_set_visible(ui, true));
    remember(gsp_draw_glow_set_visible(ui, false));
}

static void show_result(esp_gsp_handle_t ui)
{
    destroy_cards(ui);
    s_ui.result_setup_pending = true;
    remember(esp_gsp_goto_scene(ui, SCENE_RESULT, ESP_GSP_NO_TRANSITION));
}

static void setup_result_scene(esp_gsp_handle_t ui)
{
    const decision_item_t *item = &s_ui.list->items[s_ui.result_index];
    char result_first[24];
    char result_second[24];
    const bool show_continue_food =
        s_ui.category == DECISION_FOOD && !s_ui.cuisine_stage;
    s_ui.result_setup_pending = false;
    s_ui.toast_visible = false;
    s_ui.toast_elapsed_ms = 0;
    split_result_title(decision_item_title(item), result_first, result_second);
    const bool result_has_second_line = result_second[0] != '\0';
    remember(gsp_result_result_title_single_set_text(ui, result_first));
    remember(gsp_result_result_title_single_set_visible(
        ui, !result_has_second_line));
    remember(gsp_result_result_title_first_set_text(ui, result_first));
    remember(gsp_result_result_title_first_set_visible(
        ui, result_has_second_line));
    remember(gsp_result_result_title_second_set_text(ui, result_second));
    remember(gsp_result_result_title_second_set_visible(
        ui, result_has_second_line));
    remember(gsp_result_result_note_set_text(ui, decision_item_description(item)));
    remember(gsp_result_fate_line_set_text(ui, tr("命运替你选了", "Fate picked this")));
    remember(gsp_result_continue_food_label_set_text(ui, tr("继续决定", "Continue")));
    remember(gsp_result_back_food_label_set_text(ui, tr("重选菜系", "New cuisine")));
    remember(gsp_result_again_label_set_text(ui, tr("再抽一次", "Draw again")));
    remember(gsp_result_confirm_label_set_text(ui, tr("就这么定了", "That's it")));
    remember(gsp_result_toast_text_set_text(ui, tr("决定完成，去行动吧。", "Decided. Go do it.")));
    {
        const bool english = decision_locale_is_english();
        remember(gsp_result_toast_sticker_set_visible(ui, !english));
        remember(gsp_result_toast_sticker_en_set_visible(ui, english));
    }
    remember(decision_art_reset_result(ui));
    remember(decision_art_set_result(
        ui, s_ui.category, s_ui.cuisine_stage, s_ui.cuisine_index,
        s_ui.result_index));
    remember(gsp_result_continue_food_set_visible(ui, show_continue_food));
    remember(gsp_result_continue_food_label_set_visible(ui, show_continue_food));
    remember(gsp_result_back_food_set_visible(ui, show_continue_food));
    remember(gsp_result_back_food_label_set_visible(ui, show_continue_food));
    remember(gsp_result_again_button_set_visible(ui, !show_continue_food));
    remember(gsp_result_again_label_set_visible(ui, !show_continue_food));
    remember(gsp_result_confirm_set_visible(ui, !show_continue_food));
    remember(gsp_result_confirm_label_set_visible(ui, !show_continue_food));
    remember(gsp_result_toast_set_visible(ui, false));
}

static void setup_home_scene(esp_gsp_handle_t ui)
{
    const bool english = decision_locale_is_english();
    remember(gsp_home_home_background_set_visible(ui, !english));
    remember(gsp_home_home_background_en_set_visible(ui, english));
    s_ui.home_setup_pending = false;
}

static void start_spin(esp_gsp_handle_t ui)
{
    if (s_ui.spinning || s_ui.settling || s_ui.draw_setup_pending) return;
    s_ui.spinning = true;
    s_ui.elapsed_ms = 0;
    s_ui.final_motion_started = false;
    s_ui.final_tick_index = 0;
    remember(gsp_draw_start_button_set_visible(ui, false));
    remember(gsp_draw_back_button_set_visible(ui, false));
    remember(gsp_draw_draw_hint_set_text(ui, tr("别眨眼，答案马上出现。",
                                               "Don't blink. The answer is coming.")));
    decision_feedback_spin();
}

static void tick_draw(esp_gsp_handle_t ui)
{
    if (s_ui.spinning) {
        s_ui.elapsed_ms += DRAW_TICK_MS;
        const uint32_t elapsed = s_ui.elapsed_ms > DRAW_DURATION_MS ? DRAW_DURATION_MS : s_ui.elapsed_ms;
        float progress;
        if (elapsed <= DRAW_FAST_MS) {
            progress = smooth_progress((float)elapsed, (float)DRAW_FAST_MS,
                                       0.0f, (float)DRAW_FAST_PERCENT / 100.0f,
                                       0.00180f, 0.00055f);
        } else if (elapsed <= DRAW_FAST_MS + DRAW_MID_MS) {
            progress = smooth_progress((float)(elapsed - DRAW_FAST_MS),
                                       (float)DRAW_MID_MS,
                                       (float)DRAW_FAST_PERCENT / 100.0f,
                                       (float)DRAW_MID_PERCENT / 100.0f,
                                       0.00055f, 0.00025f);
        } else {
            progress = smooth_progress((float)(elapsed - DRAW_FAST_MS - DRAW_MID_MS),
                                       (float)DRAW_FINAL_MS,
                                       (float)DRAW_MID_PERCENT / 100.0f,
                                       1.0f, 0.00025f, 0.0f);
        }
        const int32_t x = TRACK_START_X +
            (int32_t)((TRACK_FINAL_X - TRACK_START_X) * progress);
#if defined(DECISION_UI_PC_SIM)
        move_cards(ui, x, false);
#else
        /* One small atomic subtree move per render tick is bounded work and
         * keeps every phase, including the final deceleration, visible. */
        remember(esp_gsp_component_set_position(
            ui, GSP_DRAW_OBJ_KEY_TRACK, x, 0));
#endif
        if (!s_ui.final_motion_started && elapsed >= DRAW_FAST_MS + DRAW_MID_MS) {
            s_ui.final_motion_started = true;
        }
        if (s_ui.final_motion_started) {
            const uint32_t final_elapsed = elapsed - DRAW_FAST_MS - DRAW_MID_MS;
            while (s_ui.final_tick_index <
                   sizeof(s_final_tick_at_ms) / sizeof(s_final_tick_at_ms[0]) &&
                   final_elapsed >= s_final_tick_at_ms[s_ui.final_tick_index]) {
                decision_feedback_tick((s_ui.final_tick_index & 1U) != 0U);
                ++s_ui.final_tick_index;
            }
        }
        if (elapsed < DRAW_DURATION_MS) return;
        s_ui.spinning = false;
        s_ui.settling = true;
        s_ui.settle_elapsed_ms = 0;
#if defined(DECISION_UI_PC_SIM)
        move_cards(ui, TRACK_FINAL_X, true);
#else
        /* Gold is a landing state, never a preview of the fixed result. */
        remember(esp_gsp_component_set_color_rgb888(
            ui, GSP_DRAW_OBJ_KEY_SLOT_7, 0xF6BF55));
#endif
        remember(gsp_draw_glow_set_visible(ui, true));
        remember(gsp_draw_draw_hint_set_text(ui, tr("命运正在落定", "Fate is landing")));
        decision_feedback_result();
        return;
    }
    if (s_ui.settling) {
        s_ui.settle_elapsed_ms += DRAW_TICK_MS;
        if (s_ui.settle_elapsed_ms >= RESULT_HOLD_MS) {
            s_ui.settling = false;
            show_result(ui);
        }
    }
}

static void choose_category(esp_gsp_handle_t ui, decision_category_t category)
{
    s_ui.category = category;
    s_ui.list = decision_category_list(category);
    s_ui.cuisine_stage = false;
    enter_draw(ui);
}

static void back_food(esp_gsp_handle_t ui)
{
    if (s_ui.category != DECISION_FOOD || s_ui.cuisine_stage) return;
    s_ui.list = decision_category_list(DECISION_FOOD);
    enter_draw(ui);
}

static void back_draw(esp_gsp_handle_t ui)
{
    if (s_ui.spinning || s_ui.settling || s_ui.draw_setup_pending) return;
    if (s_ui.category == DECISION_FOOD && s_ui.cuisine_stage) {
        /* The second food draw returns to the cuisine draw, so the user can
         * choose a different cuisine without leaving the two-level flow. */
        s_ui.cuisine_stage = false;
        s_ui.list = decision_category_list(DECISION_FOOD);
        restart_draw_in_place(ui);
        return;
    }
    /* Every first-level draw has a clear route back to category selection. */
    show_home(ui);
}

static void apply_splash_text(esp_gsp_handle_t ui)
{
    remember(gsp_splash_splash_title_set_text(ui, tr("别想了", "Don't think")));
    remember(gsp_splash_splash_note_set_text(ui, tr("今天交给命运。", "Leave today to fate.")));
}

static void choose_language(esp_gsp_handle_t ui, int lang)
{
    if (!decision_locale_save(lang)) return;
    s_lang_picked = true;
    s_ui.splash = true;
    s_ui.splash_elapsed_ms = 0;
    remember(esp_gsp_goto_scene(ui, SCENE_SPLASH, ESP_GSP_NO_TRANSITION));
}

static void on_event(esp_gsp_handle_t ui, const esp_gsp_event_t *event, void *ctx)
{
    (void)ctx;
    /* Scene navigation is asynchronous on the device.  Component setters
     * only resolve against the current scene, so initialise each page after
     * GSP has emitted its scene-ready event rather than on the next timer
     * tick (which can still belong to the previous scene on hardware). */
    if (event->type == ESP_GSP_EVENT_SCENE_CHANGED) {
        if (event->scene_id == SCENE_SPLASH) {
            apply_splash_text(ui);
        } else if (event->scene_id == SCENE_HOME && s_ui.home_setup_pending) {
            setup_home_scene(ui);
        } else if (event->scene_id == SCENE_DRAW && s_ui.draw_setup_pending) {
            setup_draw_scene(ui);
        } else if (event->scene_id == SCENE_RESULT && s_ui.result_setup_pending) {
            setup_result_scene(ui);
        }
        return;
    }
    if (gsp_language_event_is_language_en(event)) {
        choose_language(ui, 1);
    } else if (gsp_language_event_is_language_zh(event)) {
        choose_language(ui, 2);
    } else if (gsp_home_event_is_pick_food(event)) {
        decision_feedback_click();
        choose_category(ui, DECISION_FOOD);
    } else if (gsp_home_event_is_pick_activity(event)) {
        decision_feedback_click();
        choose_category(ui, DECISION_ACTIVITY);
    } else if (gsp_home_event_is_pick_friends(event)) {
        decision_feedback_click();
        choose_category(ui, DECISION_FRIENDS);
    } else if (gsp_home_event_is_pick_home(event)) {
        decision_feedback_click();
        choose_category(ui, DECISION_HOME);
    } else if (gsp_draw_event_is_start_spin(event)) {
        decision_feedback_click();
        start_spin(ui);
    } else if (gsp_draw_event_is_back_draw(event)) {
        decision_feedback_click();
        back_draw(ui);
    } else if (gsp_result_event_is_again(event)) {
        decision_feedback_click();
        enter_draw(ui);
    } else if (gsp_result_event_is_back_food(event)) {
        decision_feedback_click();
        back_food(ui);
    } else if (gsp_result_event_is_continue_food(event)) {
        decision_feedback_click();
        s_ui.cuisine_index = s_ui.result_index;
        s_ui.list = decision_cuisine_list(s_ui.cuisine_index);
        s_ui.cuisine_stage = true;
        enter_draw(ui);
    } else if (gsp_result_event_is_confirm(event)) {
        decision_feedback_go();
        s_ui.toast_visible = true;
        s_ui.toast_elapsed_ms = 0;
        remember(gsp_result_toast_set_visible(ui, true));
    }
}

static void app_tick(esp_gsp_handle_t ui, void *ctx)
{
    (void)ctx;
    if (s_ui.splash) {
        s_ui.splash_elapsed_ms += DRAW_TICK_MS;
        if (s_ui.splash_elapsed_ms >= 1000U) {
            s_ui.splash = false;
            show_home(ui);
        }
        return;
    }
    if (s_ui.toast_visible) {
        s_ui.toast_elapsed_ms += DRAW_TICK_MS;
        if (s_ui.toast_elapsed_ms >= 1000U) {
            s_ui.toast_visible = false;
            remember(gsp_result_toast_set_visible(ui, false));
            show_home(ui);
        }
    }
    tick_draw(ui);
}

esp_gsp_err_t decision_ui_init(esp_gsp_handle_t ui)
{
    if (!ui) return ESP_GSP_ERR_INVALID_ARG;
    const uint32_t seed = s_ui.random_state ? s_ui.random_state : 0x1EAF2026u;
    decision_locale_load();
    s_lang_picked = false;
    s_ui = (decision_ui_t){.ui = ui, .category = DECISION_FOOD,
                           .random_state = seed, .splash = false};
    for (unsigned i = 0; i < SLOT_COUNT; ++i) s_ui.cards[i] = ESP_GSP_WIDGET_NONE;
    s_ui.selection_line = ESP_GSP_WIDGET_NONE;
    decision_feedback_init();
    remember(esp_gsp_on_event(ui, on_event, NULL));
    /* The product uses image-based cards and custom feedback.  Disable
     * ESP-GSP's default transient press shade so every tap stays visually
     * clean while click dispatch remains enabled. */
    remember(esp_gsp_set_press_feedback_enabled(ui, false));
    s_ui.timer = esp_gsp_timer_create(ui, DRAW_TICK_MS, app_tick, NULL);
    if (!s_ui.timer) remember(ESP_GSP_ERR_NO_MEM);
    remember(esp_gsp_goto_scene(ui, SCENE_LANGUAGE, ESP_GSP_NO_TRANSITION));
    return s_ui.last_error;
}

void decision_ui_seed(unsigned int seed) { s_ui.random_state = seed ? seed : 0x1EAF2026u; }

void decision_ui_request_home(void)
{
    if (s_ui.ui) show_home(s_ui.ui);
}

void decision_ui_deinit(esp_gsp_handle_t ui)
{
    if (ui) {
        destroy_cards(ui);
        if (s_ui.timer) (void)esp_gsp_timer_delete(ui, s_ui.timer);
        (void)esp_gsp_on_event(ui, NULL, NULL);
    }
    s_ui = (decision_ui_t){0};
}
