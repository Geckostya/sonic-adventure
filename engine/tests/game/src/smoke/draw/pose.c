/* src/draw/pose.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * pose_draw_player, pose_draw_player_node, pose_action */
#include "check.h"

#include "draw/pose.c"

#include "src/smoke/smoke.h"

TEST(pose_get_count_runs)
{
    smoke_boot();
    pose_get_count();
    smoke_frames(60);
}

TEST(pose_get_matrix_runs)
{
    smoke_boot();
    pose_get_matrix(0, (void *)&smoke_zeros);
    smoke_frames(60);
}
