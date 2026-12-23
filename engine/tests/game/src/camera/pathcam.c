/* the PATHCAM routes, src/camera/pathcam.c: two paths' keys, each path
 * holding one key past its length, a route for each, and the routes'
 * table, which has room for the two and the end */
#include "check.h"

#include "camera/pathcam.c"

TEST(the_keys_have_room_for_one_past_each_length)
{
    CHECK_INT(sizeof pathcam_path0_keys / sizeof pathcam_path0_keys[0], 251);
    CHECK_INT(sizeof pathcam_path1_keys / sizeof pathcam_path1_keys[0], 250);
    CHECK_INT(sizeof(struct pathcam_key), 20);
}

TEST(the_routes_table_has_two_and_the_end)
{
    CHECK_INT(sizeof pathcam_routes / sizeof pathcam_routes[0], 3);
    CHECK_INT(sizeof pathcam_route0_paths / sizeof(void *), 1);
    CHECK_INT(sizeof pathcam_route1_paths / sizeof(void *), 1);
    CHECK_INT(PATHCAM_END, 0xffff);
}

TEST(the_stub_data_is_empty)
{
    CHECK(pathcam_path0.keys == NULL || pathcam_path0.keys == pathcam_path0_keys);
    CHECK(pathcam_path1.keys == NULL || pathcam_path1.keys == pathcam_path1_keys);
    CHECK(pathcam_route0_paths[0] == NULL || pathcam_route0_paths[0] == &pathcam_path0);
    CHECK(pathcam_route1_paths[0] == NULL || pathcam_route1_paths[0] == &pathcam_path1);
}
