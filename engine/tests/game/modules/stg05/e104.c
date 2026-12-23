/* modules/stg05/e104.c: E-104, which E-102 fights on Red Mountain: its
 * intro, its waits, jumps, flights and landings, its two launchers, its hits
 * and its end */
#include "check.h"

#include "stg05/e104.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"

#define ROBOT e104
#define NAME(x) e104_##x
#define SPEED speed
#define WAIT wait
#define LAUNCHERS launchers
#define LAUNCH_DIRS launch_dirs
#define SMOKE_AT smoke
#define TILT_SPEED tilt_speed
#define ACTIONS e104_actions
#define START e104_step
#define FIRE E104_FIRE_RIGHT
#define SHOT_SIDE E104_FIRE_LEFT
#define DOWN E104_DEFEAT
#define MISSILES e100_missile_count
#define MISSILE_LIMIT 3
#define CRUISE 120.0F
#define FLOOR 60.0F
#define HIGH_FLOOR 36.0F
#define ODDS (1.0F / 3.0F)
#define SWEEP 0x2000
#define ANIMAL animal_start_tuba
#define DOWN_SOUND "sound 530;"
#define TARGETS e104_targets
#define JET e104_jet_object
#define HEAD e104_head_object
#define TITLE TEXT_1
#define CAMERA_POINTS e104_camera_points

#include "modules/stg05/e100_cases.h"

int e100_missile_count;

void e100_missile_create(NJS_POINT3 *pos, NJS_VECTOR *dir,
                         struct collision_work *source)
{
    take_missile(pos, dir, source);
}

TEST(its_left_launcher_fires_second_then_it_stands)
{
    begin_in(E104_FIRE_LEFT);
    until(3);
    CHECK_LOG("missile 0;sound 99;");
    CHECK_INT(RECORD->motion.current, ACTION_FIRE_LEFT);
    CHECK_NEAR(missile_from.y, BODY->pos.y + 45.0F, 0.01F);
    until_mode(STAND);
}

TEST(over_a_low_floor_it_hangs_still_through_its_intro)
{
    begin();
    floor_y = 50.0F;
    BODY->pos.y = 200.0F;
    step_robo();
    step_robo();
    RECORD->SPEED.y = -3.0F;
    step_robo();
    CHECK(!(RECORD->flags & FALLS));
    CHECK_FLOAT(RECORD->SPEED.y, 0.0F);
    floor_y = 50.5F;
    step_robo();
    CHECK(RECORD->flags & FALLS);
}
