/* modules/al_race/lamps.c: rows of lamps that run through a pattern */
#include "check.h"

#include "al_race/lamps.c"

#include "things.h"

static NJS_OBJECT objects[2];
static NJS_MATERIAL lamp_mats[2][LAMPS];

void scenery_place(struct task_work *work, NJS_OBJECT *object)
{
    CHECK_PTR(object, &objects[0]);
}

/* the lamps lit in row as a pattern's bits, its first lamp the highest */
static int lit(int row)
{
    int bits = 0, i;

    for (i = 0; i < LAMPS; i++) {
        int texture = lamp_mats[row][i].attr_texId;

        CHECK_INT(texture % 100, i);
        bits = (bits << 1) | (texture >= 100);
    }
    return bits;
}

TEST(rows_run_through_the_patterns_together)
{
    static const Uint8 patterns[3] = {0x81, 0x0f, 0xff};
    static struct lamp_row rows[2];
    static Uint16 textures[2][LAMPS];
    struct lamps_kind kind = {rows, 2, textures, patterns, 3, 4};
    static const int shown[4] = {0x81, 0x0f, 0xff, 0x81};
    int i, j;

    for (i = 0; i < 2; i++) {
        rows[i].object = &objects[i];
        for (j = 0; j < LAMPS; j++) {
            rows[i].lamps[j] = &lamp_mats[i][j];
            textures[i][j] = 100 * i + j;
        }
    }
    world_begin();
    scenery_add(&lamps_desc, &kind);
    for (i = 0; i < 16; i++) {
        draws = 0;
        lamps_step(thing(0));
        CHECK_INT(lit(0), shown[i / 4]);
        CHECK_INT(lit(1), shown[i / 4]);
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[0].what, &objects[0]);
        CHECK_PTR(drawn[1].what, &objects[1]);
    }
    draws = 0;
    far_away = TRUE;
    lamps_step(thing(0));
    CHECK_INT(draws, 0);
    CHECK_INT(lit(0), 0x81);
}

TEST(the_rows_name_each_lamp_once)
{
    int row, i;

    for (row = 0; row < 4; row++) {
        const struct lamp_row *of = row < 3 ? &hall_rows[row] : course_rows;
        static NJS_MATERIAL *const first[4] = {dat_0cbc89c8, dat_0cbc8e34,
                                               dat_0cbc92a0, dat_0cbca838};
        int seen = 0;

        for (i = 0; i < LAMPS; i++) {
            seen |= 1 << (of->lamps[i] - first[row]);
        }
        CHECK_INT(seen, 0xff);
    }
}
