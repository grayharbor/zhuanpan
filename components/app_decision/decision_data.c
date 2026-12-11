// SPDX-License-Identifier: Apache-2.0

#include "decision_data.h"

#include "decision_locale.h"

#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))

static const decision_item_t s_cuisines[] = {
    {"中餐", "Chinese", "🍚", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"火锅", "Hot pot", "🍲", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"日料", "Japanese", "🍣", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"韩餐", "Korean", "🍗", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"烧烤", "Barbecue", "🍢", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"面食", "Noodles", "🍜", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"轻食", "Light meal", "🥗", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"快餐", "Fast food", "🍔", "先定菜系，再决定。", "Pick a cuisine, then decide."},
    {"咖啡甜品", "Cafe", "☕", "先定菜系，再决定。", "Pick a cuisine, then decide."},
};

/* The third source note was never shown. Keep the sentence the UI actually uses. */
#define ITEM(zh, en, icon) {zh, en, icon, "今天安稳又满足。", "A calm, satisfying day."}
static const decision_item_t s_chinese[] = {
    ITEM("盖浇饭", "Rice bowl", "🍛"), ITEM("炒饭", "Fried rice", "🍚"),
    ITEM("小炒", "Stir fry", "🥘"), ITEM("饺子", "Dumplings", "🥟"),
    ITEM("麻辣烫", "Malatang", "🌶"),
};
static const decision_item_t s_hotpot[] = {
    ITEM("麻辣火锅", "Spicy pot", "🍲"), ITEM("番茄火锅", "Tomato pot", "🍅"),
    ITEM("菌汤火锅", "Mushroom pot", "🍄"), ITEM("串串香", "Skewers", "🍢"),
};
static const decision_item_t s_japanese[] = {
    ITEM("拉面", "Ramen", "🍜"), ITEM("寿司", "Sushi", "🍣"),
    ITEM("咖喱饭", "Curry rice", "🍛"), ITEM("乌冬面", "Udon", "🍜"),
    ITEM("炸猪排饭", "Katsu rice", "🍱"),
};
static const decision_item_t s_korean[] = {
    ITEM("石锅拌饭", "Bibimbap", "🍲"), ITEM("部队锅", "Army stew", "🍜"),
    ITEM("韩式炸鸡", "Korean chicken", "🍗"), ITEM("冷面", "Cold noodles", "🥣"),
};
static const decision_item_t s_barbecue[] = {
    ITEM("烤串", "Grill skewers", "🍢"), ITEM("烤肉", "Barbecue", "🥩"),
    ITEM("烤鱼", "Grilled fish", "🐟"), ITEM("烤冷面", "Grilled noodles", "🥞"),
};
static const decision_item_t s_noodles[] = {
    ITEM("牛肉面", "Beef noodles", "🍜"), ITEM("重庆小面", "Chongqing noodles", "🌶"),
    ITEM("螺蛳粉", "Snail noodles", "🍜"), ITEM("拌面", "Mixed noodles", "🥢"),
    ITEM("刀削面", "Knife noodles", "🍜"),
};
static const decision_item_t s_light[] = {
    ITEM("沙拉", "Salad", "🥗"), ITEM("三明治", "Sandwich", "🥪"),
    ITEM("鸡胸肉饭", "Chicken rice", "🍱"), ITEM("酸奶碗", "Yogurt bowl", "🥣"),
};
static const decision_item_t s_fastfood[] = {
    ITEM("汉堡", "Burger", "🍔"), ITEM("炸鸡", "Fried chicken", "🍗"),
    ITEM("披萨", "Pizza", "🍕"), ITEM("便利店饭团", "Rice ball", "🍙"),
};
static const decision_item_t s_dessert[] = {
    ITEM("咖啡", "Coffee", "☕"), ITEM("奶茶", "Milk tea", "🧋"),
    ITEM("蛋糕", "Cake", "🍰"), ITEM("冰淇淋", "Ice cream", "🍦"),
    ITEM("可丽饼", "Crepe", "🥞"),
};
static const decision_item_t s_activity[] = {
    ITEM("出去散步", "Take a walk", "🚶"), ITEM("看一部电影", "Watch a movie", "🎬"),
    ITEM("去咖啡馆\n坐坐", "Cafe\nsit a while", "☕"), ITEM("做二十分钟\n运动", "Move for\n20 minutes", "🏃"),
    ITEM("读书半小时", "Read a while", "📚"), ITEM("逛商场", "Walk the mall", "🛍"),
    ITEM("整理桌面", "Tidy the desk", "🧹"), ITEM("学一个小\n技能", "Learn a\nsmall skill", "✨"),
    ITEM("约一个朋友\n聊天", "Chat with\na friend", "💬"), ITEM("好好休息", "Rest well", "🛋"),
};
static const decision_item_t s_friends[] = {
    ITEM("一起吃饭", "Eat together", "🍽"), ITEM("看电影", "See a movie", "🎬"),
    ITEM("唱歌", "Karaoke", "🎤"), ITEM("玩桌游", "Board games", "🎲"),
    ITEM("去公园散步", "Walk in a park", "🌳"), ITEM("逛街", "Go shopping", "🛍"),
    ITEM("打球", "Play ball", "🏀"), ITEM("去咖啡馆\n聊天", "Cafe\nchat", "☕"),
    ITEM("在家一起\n做饭", "Cook\nat home", "🍳"), ITEM("看展览", "See a show", "🖼"),
};
static const decision_item_t s_home[] = {
    ITEM("看一部电影", "Watch a movie", "🎬"), ITEM("打一局游戏", "Play a game", "🎮"),
    ITEM("做一道简单\n料理", "Cook a\nsimple dish", "🍳"), ITEM("洗澡护肤", "Bath and care", "🛁"),
    ITEM("看书", "Read a book", "📖"), ITEM("听播客", "Listen", "🎧"),
    ITEM("收拾房间", "Tidy the room", "🧺"), ITEM("拉伸十五\n分钟", "Stretch\n15 minutes", "🧘"),
    ITEM("写几句话\n日记", "Write a\nfew lines", "✍"), ITEM("什么也不做\n好好休息", "Do nothing\nand rest", "🌙"),
};

static const decision_list_t s_cuisine_lists[] = {
    {"今晚吃什么？", "What tonight?", s_chinese, COUNT_OF(s_chinese)},
    {"今晚吃什么？", "What tonight?", s_hotpot, COUNT_OF(s_hotpot)},
    {"今晚吃什么？", "What tonight?", s_japanese, COUNT_OF(s_japanese)},
    {"今晚吃什么？", "What tonight?", s_korean, COUNT_OF(s_korean)},
    {"今晚吃什么？", "What tonight?", s_barbecue, COUNT_OF(s_barbecue)},
    {"今晚吃什么？", "What tonight?", s_noodles, COUNT_OF(s_noodles)},
    {"今晚吃什么？", "What tonight?", s_light, COUNT_OF(s_light)},
    {"今晚吃什么？", "What tonight?", s_fastfood, COUNT_OF(s_fastfood)},
    {"今晚吃什么？", "What tonight?", s_dessert, COUNT_OF(s_dessert)},
};
static const decision_list_t s_categories[] = {
    {"今天吃什么？", "What to eat?", s_cuisines, COUNT_OF(s_cuisines)},
    {"今天干嘛？", "What to do?", s_activity, COUNT_OF(s_activity)},
    {"和朋友做什么？", "With friends?", s_friends, COUNT_OF(s_friends)},
    {"宅家做什么？", "Stay in?", s_home, COUNT_OF(s_home)},
};

const decision_list_t *decision_category_list(decision_category_t category)
{
    return category < DECISION_CATEGORY_COUNT ? &s_categories[category] : NULL;
}
const decision_list_t *decision_cuisine_list(size_t index)
{
    return index < COUNT_OF(s_cuisine_lists) ? &s_cuisine_lists[index] : NULL;
}
size_t decision_cuisine_count(void) { return COUNT_OF(s_cuisine_lists); }

const char *decision_item_title(const decision_item_t *item)
{
    if (!item) return "";
    return decision_locale_is_english() ? item->title_en : item->title;
}
const char *decision_item_description(const decision_item_t *item)
{
    if (!item) return "";
    return decision_locale_is_english() ? item->description_en : item->description;
}
const char *decision_list_question(const decision_list_t *list)
{
    if (!list) return decision_locale_is_english() ? "What today?" : "今天做什么？";
    return decision_locale_is_english() ? list->question_en : list->question;
}
const char *decision_category_question(decision_category_t category)
{
    return decision_list_question(decision_category_list(category));
}

size_t decision_item_art_index(decision_category_t category, bool cuisine_stage,
                               size_t cuisine_index, size_t item_index)
{
    if (category == DECISION_FOOD) {
        const size_t food_index = cuisine_stage ? cuisine_index : item_index;
        return food_index < 9U ? food_index : DECISION_ART_NONE;
    }
    if (item_index >= 10U) return DECISION_ART_NONE;
    switch (category) {
    case DECISION_ACTIVITY: return 9U + item_index;
    case DECISION_FRIENDS:  return 19U + item_index;
    case DECISION_HOME:     return 29U + item_index;
    default:                return DECISION_ART_NONE;
    }
}
