/* modules/stg02/e103.c: E-103, which E-102 fights in Windy Valley: its
 * intro, its waits, jumps, flights and landings, its shots, its hits and its
 * end */
#include "check.h"

#include "stg02/e103.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"

#define ROBOT e103
#define NAME(x) e103_##x
#define SPEED velocity
#define WAIT countdown
#define LAUNCHERS shot_pos
#define LAUNCH_DIRS shot_dir
#define SMOKE_AT smoke_pos
#define TILT_SPEED pitch_speed
#define ACTIONS e103_actions
#define START e103_start
#define FIRE E103_SHOOT
#define SHOT_SIDE E103_STAND
#define DOWN E103_FALL
#define MISSILES e103_missile_count
#define CRUISE (-470.0F)
#define FLOOR (-520.0F)
#define HIGH_FLOOR (-670.1F)
#define ODDS 0.5F
#define SWEEP 0xe000
#define ANIMAL animal_start_oum
#define DOWN_SOUND "sound 531;"
#define TARGETS e103_targets
#define JET e103_jet_object
#define HEAD e103_head_object
#define TITLE e103_boss_title
#define CAMERA_POINTS e103_camera_points

#include "modules/stg05/e100_cases.h"

int e103_missile_count;

void e103_missile_create(NJS_POINT3 *pos, NJS_VECTOR *dir,
                         struct collision_work *source)
{
    take_missile(pos, dir, source);
}

TEST(high_above_the_floor_it_hangs_through_its_intro)
{
    begin();
    step_robo();
    BODY->pos.y = REST + 150.0F;
    RECORD->SPEED.y = 0.0F;
    step_robo();
    CHECK(!(RECORD->flags & FALLS));
    BODY->pos.y = REST + 149.5F;
    step_robo();
    CHECK(RECORD->flags & FALLS);
}
