/* modules/advertise/sound.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/sound.c"

#include "src/smoke/smoke.h"

TEST(se_open_runs)
{
    smoke_boot();
    se_open();
    smoke_frames(60);
}

TEST(se_close_runs)
{
    smoke_boot();
    se_close();
    smoke_frames(60);
}

TEST(se_move_runs)
{
    smoke_boot();
    se_move();
    smoke_frames(60);
}

TEST(se_choose_runs)
{
    smoke_boot();
    se_choose();
    smoke_frames(60);
}

TEST(se_cancel_runs)
{
    smoke_boot();
    se_cancel();
    smoke_frames(60);
}

TEST(advertise_sound_init_runs)
{
    smoke_boot();
    advertise_sound_init();
    smoke_frames(60);
}

TEST(advertise_sound_stop_runs)
{
    smoke_boot();
    advertise_sound_stop();
    smoke_frames(60);
}

TEST(advertise_music_stop_runs)
{
    smoke_boot();
    advertise_music_stop();
    smoke_frames(60);
}

TEST(advertise_music_state_runs)
{
    smoke_boot();
    advertise_music_state();
    smoke_frames(60);
}

TEST(advertise_music_start_runs)
{
    smoke_boot();
    advertise_music_start(0);
    smoke_frames(60);
}

TEST(advertise_music_play_runs)
{
    smoke_boot();
    advertise_music_play(0);
    smoke_frames(60);
}

TEST(advertise_voice_summary_runs)
{
    smoke_boot();
    advertise_voice_summary(0);
    smoke_frames(60);
}

TEST(advertise_voice_play_runs)
{
    smoke_boot();
    advertise_voice_play(0);
    smoke_frames(60);
}
