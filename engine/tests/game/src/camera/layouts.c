/* each act's camera collisions, src/camera/layouts.c: a table of
 * STAGE_COUNT stages by STAGE_ACTS acts, each entry null or a camera area
 * the stage's files fill. the build's own data holds no areas, so the
 * case pins the table's shape and that every entry starts null */
#include "check.h"

#include "camera/layouts.c"

TEST(a_table_of_every_stage_and_act)
{
    CHECK_INT(sizeof camera_layouts,
              STAGE_COUNT * STAGE_ACTS * sizeof(struct camera_collision *));
    CHECK_INT(sizeof camera_layouts[0], STAGE_ACTS * sizeof(void *));
}

TEST(every_entry_starts_null_in_the_stub_data)
{
    int stage;
    int act;

    for (stage = 0; stage < STAGE_COUNT; stage++) {
        for (act = 0; act < STAGE_ACTS; act++) {
            CHECK_PTR(camera_layouts[stage][act], NULL);
        }
    }
}

TEST(entries_are_writable)
{
    static struct camera_collision area[1];

    camera_layouts[STAGE_COUNT - 1][STAGE_ACTS - 1] = area;
    CHECK_PTR(camera_layouts[STAGE_COUNT - 1][STAGE_ACTS - 1], area);
}
