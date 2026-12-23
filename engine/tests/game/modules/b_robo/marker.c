/* modules/b_robo/marker.c: the marker ZERO's laser leaves on player 0: its
 * lock, its shrink, its spin as he winds up, and how it lets go */
#include "check.h"

#include <ninja.h>
#include <string.h>

void draw_faces(NJS_POINT3COL *p, Int n, Uint32 attr);
#define njDrawTriangle3D draw_faces
#include "b_robo/marker.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"

#include "modules/b_chaos0/children.h"

#define MARK CHILD(0)

static NJS_MATRIX stack[16];
static Bool reached;
static int faces;
static NJS_POINT3 seen_at;
static Float seen_size;

Bool erobo_beam_reached(void)
{
    return reached;
}

void draw_faces(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F}, one = {1.0F, 0.0F, 0.0F}, end;

    CHECK_PTR(p, &marker_faces);
    CHECK_INT(n, 3);
    CHECK_INT((int)attr, NJD_TRANSPARENT | NJD_DRAW_CONNECTED);
    njCalcPoint(NULL, &middle, &seen_at);
    njCalcPoint(NULL, &one, &end);
    seen_size = njDistanceP2P(&seen_at, &end);
    faces++;
}

void njColorBlendingMode(Int target, Int mode)
{
    (void)target;
    (void)mode;
}

static void begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    reached = TRUE;
    faces = 0;
    frame_step = 0;
    hero.pos.y = 10.0F;
    erobo_marker_wind_up(); /* a request of before, which it drops */
    erobo_marker_create();
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(a_marker_shrinks_onto_player_0)
{
    NJS_POINT3 lock;

    begin();
    erobo_marker_get_lock(&lock);
    CHECK_FLOAT(lock.x, 100.0F);
    CHECK_FLOAT(lock.y, 10.0F);
    step(1);
    CHECK_FLOAT(MARK->scl.x, 100.0F);
    CHECK_INT(MARK->ang.y, 0x5555);
    CHECK_INT((int)marker_colors[4].color, (int)YELLOW);
    CHECK_NEAR(seen_size, 100.0F, 1e-2F);
    hero.pos.x = 120.0F;
    step(1);
    erobo_marker_get_lock(&lock);
    CHECK_FLOAT(lock.x, 120.0F);
    CHECK_FLOAT(lock.y, 15.0F);
    CHECK_NEAR(MARK->scl.x, 80.0F, 1e-3F);
    CHECK_FLOAT(seen_at.x, 120.0F);
    step(10);
    CHECK_NEAR(MARK->scl.x, 8.59F, 1e-2F);
    step(1);
    CHECK_FLOAT(MARK->scl.x, 8.0F);
    step(1);
    CHECK_FLOAT(MARK->scl.x, 8.0F);
    CHECK_INT(MARK->mode, MARKER_LOCK);
}

TEST(its_red_goes_toward_yellow_and_back)
{
    begin();
    step(2);
    CHECK_INT(MARK->ang.x, 0x200);
    CHECK_INT(MARK->ang.y, 0x5755);
    CHECK_INT((int)marker_colors[0].color, (int)0xa0ff0800);
    step(30);
    CHECK_INT(marker_colors[0].argb.g, 0xf8);
    step(1);
    CHECK_INT(marker_colors[0].argb.g, 0);
}

TEST(a_wind_up_holds_the_lock_and_spins_faster)
{
    begin();
    step(3);
    erobo_marker_wind_up();
    step(1);
    CHECK_INT(MARK->mode, MARKER_WIND_UP);
    CHECK_FLOAT(MARK->scl.x, 10.0F);
    CHECK_INT(MARK->ang.x, 0x600);
    hero.pos.x = 500.0F;
    step(1);
    CHECK_INT(MARK->ang.x, 0xc00);
    CHECK_FLOAT(seen_at.x, 100.0F);
    CHECK_INT((int)marker_colors[2].color, (int)RED);
    CHECK_INT(MARK->mode, MARKER_WIND_UP);
}

TEST(it_lets_go_when_told_or_when_the_laser_misses)
{
    static const struct {
        Bool winding, told, reached;
        int mode;
        Float size;
    } cases[] = {{FALSE, FALSE, FALSE, MARKER_LOST, 8.0F},
                 {FALSE, TRUE, TRUE, MARKER_LOST, 8.0F},
                 {TRUE, FALSE, FALSE, MARKER_LOST, 10.0F},
                 {TRUE, TRUE, TRUE, MARKER_LOST, 10.0F},
                 {TRUE, FALSE, TRUE, MARKER_WIND_UP, 10.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        step(2);
        if (cases[i].winding) {
            erobo_marker_wind_up();
            step(1);
        }
        if (cases[i].told) {
            erobo_marker_lose();
        }
        reached = cases[i].reached;
        step(1);
        CHECK_INT(MARK->mode, cases[i].mode);
        CHECK_FLOAT(MARK->scl.x, cases[i].size);
    }
    /* a miss beats a wind-up asked in the same step */
    begin();
    step(2);
    erobo_marker_wind_up();
    reached = FALSE;
    step(1);
    CHECK_INT(MARK->mode, MARKER_LOST);
    CHECK_FLOAT(MARK->scl.x, 8.0F);
}

TEST(lost_it_waits_swells_and_goes)
{
    int winding, steps;

    for (winding = 0; winding < 2; winding++) {
        begin();
        step(2);
        if (winding) {
            erobo_marker_wind_up();
            step(1);
        }
        erobo_marker_lose();
        step(1);
        step(29);
        CHECK_INT(MARK->mode, MARKER_LOST);
        step(1);
        CHECK_INT(MARK->mode, MARKER_SWELL);
        CHECK_INT((int)marker_colors[1].color, (int)BLUE);
        step(1);
        CHECK_NEAR(MARK->scl.x, winding ? 10.9F : 8.9F, 1e-4F);
        for (steps = 1; !killed; steps++) {
            CHECK(steps < 50);
            step(1);
        }
        CHECK_INT(steps, winding ? 27 : 26);
        CHECK_INT(faces, (winding ? 3 : 2) + 1 + 30 + steps - 1);
    }
}

TEST(it_draws_on_a_frames_first_step_alone)
{
    begin();
    CHECK_PTR(children[0].task.draw, marker_draw);
    step(1);
    frame_step = 1;
    step(3);
    CHECK_INT(faces, 1);
    CHECK_NEAR(MARK->scl.x, 51.2F, 1e-3F);
}

TEST(without_a_task_the_old_lock_and_request_stay)
{
    NJS_POINT3 lock;

    begin();
    no_tasks = TRUE;
    hero.pos.x = 7.0F;
    erobo_marker_lose();
    erobo_marker_create();
    erobo_marker_get_lock(&lock);
    CHECK_FLOAT(lock.x, 100.0F);
    CHECK_INT(marker_request, REQUEST_LOSE);
}
