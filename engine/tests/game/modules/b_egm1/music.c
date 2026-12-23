/* modules/b_egm1/music.c: the fight's music comes on the wait's third step */
#include "check.h"

#include <ninja.h>

#include "b_egm1/music.c"

#define CHILD_FLAGS 0
#include "modules/b_egm1/hornet.h"

static int resets, asked;

void stream_reset(void)
{
    resets++;
}

void stream_request_music(int music)
{
    CHECK_INT(music, MUSIC_BOSSALL);
    asked++;
}

TEST(the_music_comes_on_the_third_step)
{
    hornet_begin(FLIGHT_START);
    eggmobile1_music_start();
    CHECK_INT(resets, 1);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_INT(asked, 0);
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(asked, 1);
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    eggmobile1_music_start();
    CHECK_INT(resets, 2);
    CHECK_INT(made, 1);
    eggmobile1_music_stop();
    CHECK_INT(asked, 1);
}
