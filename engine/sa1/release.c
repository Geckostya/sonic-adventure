/* what the build's release does another way than the reference, in code the
 * reference's source holds: each answers 0 for the reference, whose code
 * stands as it is, and marks.py has that code ask */
#include <string.h>

#include "native.h"

/* the US disc's stage_load, at 0x8c04e490 of its 1ST_READ.BIN, starts no
 * fade from black as it loads the textures, where the reference's does. so
 * a stage that enters by STAGE_ENTER, as a demo's does, has held its black
 * already when the load ends: the black lifts over the frames after, the
 * time starts once it has, and the reference's holds the black again, leaves
 * STAGE_FADE_IN at once and shows the stage whole */
/* the US disc's player_accel_board_air, at 0x8c07061c, turns a board in the
 * air: with no stick, at trot_speed or slower, it turns toward the way down
 * the slope under it, 0x200 a step, where the reference's keeps its heading.
 * a demo the US disc recorded on a board counts on it */
int native_board_air_turns(void)
{
    return !strcmp(native_version, "us");
}

int native_stage_load_keeps_fade(void)
{
    return !strcmp(native_version, "us");
}

/* the US disc's Final Egg list gives E HIYOKO robo_init's step, where the
 * reference's gives hiyoko_step, so its sets' E HIYOKO rows place a robo */
int native_hiyoko_places_robo(void)
{
    return !strcmp(native_version, "us");
}
