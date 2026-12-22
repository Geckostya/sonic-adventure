/* src/stage/act.c: an act changed in place */
#include "check.h"

#include "stage/act.c"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static char notes[256];

static void note(const char *format, int value)
{
    size_t length = strlen(notes);

    snprintf(notes + length, sizeof(notes) - length, format, value);
}

void music_end(void)
{
    note("end ", 0);
}

void music_start(int music)
{
    note("music:%d ", music);
}

void world_change_act(Sint16 by)
{
    note("world:%d ", by);
}

void placement_change_act(Sint16 by)
{
    note("placements:%d ", by);
}

void camera_change_act(Sint16 by)
{
    note("camera:%d ", by);
}

void stage_change_act(Sint16 by)
{
    note("stage:%d ", by);
}

void player_place_start(Sint8 player)
{
    note("place:%d ", player);
}

TEST(an_act_changes_with_its_music)
{
    act_change(1, 12);
    CHECK_STR(notes, "end world:1 placements:1 camera:1 stage:1 place:0 "
                     "music:12 ");
}

TEST(music_0_is_a_track)
{
    act_change(-2, 0);
    CHECK_STR(notes, "end world:-2 placements:-2 camera:-2 stage:-2 place:0 "
                     "music:0 ");
}

TEST(a_negative_music_leaves_silence)
{
    act_change(1, -1);
    CHECK_STR(notes, "end world:1 placements:1 camera:1 stage:1 place:0 ");
}
