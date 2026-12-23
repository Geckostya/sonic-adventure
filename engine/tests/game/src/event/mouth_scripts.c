/* the mouth scripts, src/event/mouth_scripts.c: 31 scripts of keys and the
 * table that numbers them. the build's stub data leaves the keys and table
 * zero, so the cases pin each script's length and the table's size */
#include "check.h"

#include "event/mouth_scripts.c"

#define KEYS(script) ((int)(sizeof script / sizeof script[0]))

TEST(each_scripts_length)
{
    static const int lengths[EVENT_MOUTH_SCRIPTS] = {
        2, 8, 10, 8, 4, 9, 9, 9, 4, 4, 8, 8, 4, 3, 3, 4,
        10, 4, 4, 6, 5, 2, 4, 5, 2, 2, 2, 2, 2, 2, 5};
    const int found[EVENT_MOUTH_SCRIPTS] = {
        KEYS(mouth_script_0),  KEYS(mouth_script_1),  KEYS(mouth_script_2),
        KEYS(mouth_script_3),  KEYS(mouth_script_4),  KEYS(mouth_script_5),
        KEYS(mouth_script_6),  KEYS(mouth_script_7),  KEYS(mouth_script_8),
        KEYS(mouth_script_9),  KEYS(mouth_script_10), KEYS(mouth_script_11),
        KEYS(mouth_script_12), KEYS(mouth_script_13), KEYS(mouth_script_14),
        KEYS(mouth_script_15), KEYS(mouth_script_16), KEYS(mouth_script_17),
        KEYS(mouth_script_18), KEYS(mouth_script_19), KEYS(mouth_script_20),
        KEYS(mouth_script_21), KEYS(mouth_script_22), KEYS(mouth_script_23),
        KEYS(mouth_script_24), KEYS(mouth_script_25), KEYS(mouth_script_26),
        KEYS(mouth_script_27), KEYS(mouth_script_28), KEYS(mouth_script_29),
        KEYS(mouth_script_30)};
    int i;

    for (i = 0; i < EVENT_MOUTH_SCRIPTS; i++) {
        CHECK_INT(found[i], lengths[i]);
    }
}

TEST(the_table_numbers_31)
{
    CHECK_INT(sizeof event_mouth_scripts / sizeof(void *), 31);
    CHECK_INT(sizeof(struct event_mouth_key), 2);
}
