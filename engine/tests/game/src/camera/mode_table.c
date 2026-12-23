/* the camera's mode table, src/camera/mode_table.c: the adjust modes, and
 * the table of counts and lists. the US release spells the table out; the
 * Japanese one reads it from the image's data */
#include "check.h"

#include "camera/mode_table.c"

TEST(an_adjust_mode_for_each_number)
{
    CHECK_INT(sizeof camera_adjust_list / sizeof camera_adjust_list[0],
              CAMERA_ADJUSTS);
    CHECK_INT(CAMERA_ADJUSTS, 27);
}

TEST(each_releases_mode_count)
{
#ifdef SA_US
    CHECK_INT(CAMERA_MODES, 76);
#else
    CHECK_INT(CAMERA_MODES, 72);
#endif
}

#ifdef SA_US
TEST(us_the_table_names_its_lists_and_counts)
{
    CHECK_INT(camera_mode_table.mode_count, CAMERA_MODES);
    CHECK_INT(camera_mode_table.adjust_count, CAMERA_ADJUSTS);
    CHECK_PTR(camera_mode_table.modes, camera_mode_list);
    CHECK_PTR(camera_mode_table.adjusts, camera_adjust_list);
}
#else
TEST(jp_the_table_comes_from_the_data)
{
    /* zeros in the build's stub data */
    CHECK_INT(camera_mode_table.mode_count, 0);
    CHECK_PTR(camera_mode_table.modes, NULL);
}
#endif
