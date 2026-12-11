/* SPDX-License-Identifier: Apache-2.0
 * Host test for the copy tables and language selection. It does not open NVS.
 */
#include <stdio.h>
#include <string.h>

#include "decision_data.h"
#include "decision_locale.h"

static int s_failures;

static void expect(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL %s\n", message);
        s_failures++;
    }
}

int main(void)
{
    const decision_list_t *food = decision_category_list(DECISION_FOOD);

    expect(decision_cuisine_count() == 9U, "nine cuisines");
    expect(food != NULL && food->count == 9U, "food list");
    expect(!decision_locale_is_english(), "default is Chinese");
    expect(strcmp(decision_list_question(food), "今天吃什么？") == 0, "Chinese question");
    expect(strcmp(decision_item_title(food->items), "中餐") == 0, "Chinese title");

    expect(decision_locale_save(1), "select English");
    expect(decision_locale_is_english(), "English is current");
    expect(strcmp(decision_item_title(food->items), "Chinese") == 0, "English title");
    expect(strcmp(decision_list_question(food), "What to eat?") == 0, "English question");

    expect(!decision_locale_save(0), "reject an invalid language");
    expect(decision_locale_is_english(), "invalid save keeps English");

    expect(decision_locale_save(2), "select Chinese");
    expect(strcmp(decision_item_title(food->items), "中餐") == 0, "Chinese title restored");
    expect(decision_item_art_index(DECISION_ACTIVITY, false, 0, 0) == 9U, "activity art");
    expect(decision_item_art_index(DECISION_FOOD, true, 3, 0) == 3U, "cuisine art");
    expect(decision_category_list(DECISION_CATEGORY_COUNT) == NULL, "unknown category");
    expect(decision_item_title(NULL)[0] == '\0', "missing item");

    if (s_failures != 0) {
        fprintf(stderr, "%d checks failed\n", s_failures);
        return 1;
    }
    puts("decision data checks passed");
    return 0;
}
