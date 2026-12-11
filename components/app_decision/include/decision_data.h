// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stddef.h>
#include <stdbool.h>

typedef struct {
    const char *title;
    const char *title_en;
    const char *emoji;
    const char *description;
    const char *description_en;
} decision_item_t;

typedef enum {
    DECISION_FOOD = 0,
    DECISION_ACTIVITY,
    DECISION_FRIENDS,
    DECISION_HOME,
    DECISION_CATEGORY_COUNT,
} decision_category_t;

typedef struct {
    const char *question;
    const char *question_en;
    const decision_item_t *items;
    size_t count;
} decision_list_t;

/* All choices are compiled into firmware; edit this table to change content. */
const decision_list_t *decision_category_list(decision_category_t category);
const decision_list_t *decision_cuisine_list(size_t cuisine_index);
size_t decision_cuisine_count(void);
const char *decision_category_question(decision_category_t category);
const char *decision_item_title(const decision_item_t *item);
const char *decision_item_description(const decision_item_t *item);
const char *decision_list_question(const decision_list_t *list);

/* Static GSP art is ordered food[0..8], activity[0..9], friends[0..9],
 * home[0..9]. Food's second step intentionally retains the cuisine icon. */
#define DECISION_ART_NONE ((size_t)-1)
size_t decision_item_art_index(decision_category_t category, bool cuisine_stage,
                               size_t cuisine_index, size_t item_index);
