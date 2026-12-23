/* modules/b_egm1/shots.c: the Egg Hornet's volleys: when each missile goes,
 * the curve it takes, how long it follows, and its end */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm1/shots.c"

#define CHILD_FLAGS (flags & TASK_WORK)
#define OWN_SOUND_AT
#include "modules/b_egm1/hornet.h"

static NJS_POINT3 target, puff_at, bang_at, drawn_at, nose_at;
static NJS_VECTOR puff_speed;
static int puffs, bangs, rumbles, blasts_heard, drawn;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)y;
    (void)z;
    CHECK_INT(se, 456);
    CHECK_INT(volume, 20);
    CHECK_FLOAT(x, CHILD(1)->pos.x);
    blasts_heard++;
    return 0;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    bang_at = *pos;
    bangs++;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 0.5F);
    puff_at = *pos;
    puff_speed = *speed;
    puffs++;
}

void rumble_weak(void)
{
    rumbles++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm1mis_texlist);
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &egg_hornet_missile_object);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    nose_at = placed(0.0F, 0.0F, 1.0F);
    drawn++;
}

/* the volley is child 0 */
static void begin(int count)
{
    struct volley volley;

    hornet_begin(FLIGHT_FIRE);
    puffs = bangs = rumbles = blasts_heard = drawn = 0;
    target = boss_body.pos;
    target.x += 28.36F; /* straight ahead of the launcher on side 1 */
    target.y += 3.9F;
    target.z += 203.0F;
    volley.owner = &boss_body;
    volley.target = &target;
    volley.interval = 14;
    volley.follow_interval = 22;
    volley.count = (Uint16)count;
    egg_hornet_volley_create(&volley);
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

#define MISSILE(i) ((struct missile *)children[i].task.extra)

TEST(a_volley_fires_its_shots_by_turns)
{
    int i;

    begin(6);
    for (i = 0; i < 6; i++) {
        step(0, i == 0 ? 1 : 13);
        CHECK_INT(made, i == 0 ? 2 : 1 + i);
        if (i > 0) {
            step(0, 1);
            CHECK_INT(made, 2 + i);
        }
        CHECK_LOG("sound 1c7;");
        CHECK_NEAR(CHILD(1 + i)->pos.x, 832.0F + (i % 2 ? 28.36F : -28.36F),
                   1e-2F);
        CHECK_NEAR(CHILD(1 + i)->pos.y, 188.9F, 1e-2F);
        CHECK_NEAR(CHILD(1 + i)->pos.z, 1003.0F, 1e-2F);
        CHECK_INT(MISSILE(1 + i)->follow_steps, i * 8);
        CHECK_INT(children[1 + i].collision.kind, COLLISION_ITEM);
        CHECK_INT(killed, i == 5);
    }
}

TEST(the_launchers_turn_with_him)
{
    NJS_POINT3 pos;

    begin(1);
    boss_body.ang.y = 0x4000;
    egg_hornet_missile_launcher(&boss_body, &pos, 1);
    CHECK_AT(pos, 835.0F, 188.9F, 1000.0F - 28.36F);
    egg_hornet_missile_launcher(&boss_body, &pos, 0);
    CHECK_AT(pos, 835.0F, 188.9F, 1000.0F + 28.36F);
}

TEST(each_shot_sets_out_its_own_way)
{
    /* half of 200 along z, turned up by x and then about y */
    static const NJS_VECTOR ways[] = {
        {-48.30F, -25.88F, 83.65F}, {29.88F, -70.71F, 64.09F},
        {-46.98F, -57.36F, 67.10F}, {43.30F, -50.0F, 75.0F},
        {-31.0F, -42.26F, 85.17F},  {56.49F, -17.36F, 80.67F}};
    NJS_POINT3 from = {10.0F, 20.0F, 30.0F}, to = {10.0F, 20.0F, 230.0F};
    int i;

    for (i = 0; i < 6; i++) {
        begin(6);
        egg_hornet_missile_create(&from, &to, &egg_hornet_volley_angles[i], 9);
        CHECK_AT(MISSILE(1)->path.start, 10.0F, 20.0F, 30.0F);
        CHECK_AT(MISSILE(1)->path.end, 10.0F, 20.0F, 230.0F);
        CHECK_AT(MISSILE(1)->path.control, 10.0F + ways[i].x, 20.0F + ways[i].y,
                 30.0F + ways[i].z);
        CHECK_NEAR(MISSILE(1)->time_step, 0.015F, 1e-6F); /* 1.5 of 100 */
        CHECK_INT(MISSILE(1)->follow_steps, 9);
        CHECK_INT(CHILD(1)->ang.y, 0);
        CHECK_INT(CHILD(1)->ang.x, 0);
        CHECK_INT(children[1].collision.flags & COLLISION_TARGET, 0);
    }
    egg_hornet_missile_create(&to, &to, &egg_hornet_volley_angles[0], 0);
    CHECK_FLOAT(MISSILE(2)->time_step, 1.0F); /* no way to go */
    no_tasks = TRUE;
    egg_hornet_missile_create(&from, &to, &egg_hornet_volley_angles[0], 0);
    CHECK_INT(made, 3);
}

TEST(a_missile_follows_its_target_for_a_while)
{
    static const struct angles straight = {0, 0, 0};
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F}, to = {0.0F, 0.0F, 200.0F};

    begin(1);
    egg_hornet_missile_create(&from, &to, &straight, 2);
    to.x = 5.0F;
    step(1, 1);
    CHECK_FLOAT(MISSILE(1)->path.end.x, 5.0F);
    to.y = 6.0F;
    to.z = 180.0F;
    step(1, 1);
    CHECK_FLOAT(MISSILE(1)->path.end.y, 6.0F);
    CHECK_FLOAT(MISSILE(1)->path.end.z, 180.0F);
    to.x = 100.0F;
    step(1, 1);
    CHECK_FLOAT(MISSILE(1)->path.end.x, 5.0F);
    CHECK_INT(MISSILE(1)->follow_steps, 0);
}

TEST(a_missile_flies_trails_and_blows_up)
{
    static const struct angles straight = {0, 0, 0};
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F}, to = {0.0F, 0.0F, 200.0F};
    int i;

    begin(1);
    egg_hornet_missile_create(&from, &to, &straight, 0);
    for (i = 1; i <= 66; i++) {
        step(1, 1);
        CHECK_NEAR(CHILD(1)->pos.z, 3.0F * (Float)i, 0.01F);
        CHECK_INT(puffs, i / 2);
        CHECK_INT(registered, i);
        CHECK_INT(drawn, i);
    }
    CHECK_AT(puff_at, 0.0F, 0.0F, 198.0F);
    CHECK_AT(puff_speed, 0.0F, 0.0F, -3.0F);
    CHECK_INT(killed, 0);
    step(1, 1);
    CHECK_INT(killed, 1);
    CHECK_INT(bangs, 1);
    CHECK_INT(rumbles, 1);
    CHECK_INT(blasts_heard, 1);
    CHECK_FLOAT(bang_at.z, CHILD(1)->pos.z); /* where it last was */
    CHECK_INT(registered, 66);
    CHECK_INT(drawn, 66);
}

TEST(a_missile_points_where_it_goes_within_limits)
{
    static const struct {
        NJS_POINT3 to;
        int yaw, pitch;
    } cases[] = {{{0.0F, 0.0F, 200.0F}, 0, 0},
                 {{100.0F, 0.0F, 100.0F}, 0x2000, 0},
                 {{0.0F, 20.0F, 200.0F}, 0, -1040},
                 {{0.0F, -20.0F, 200.0F}, 0, 1040},
                 {{0.0F, 300.0F, 100.0F}, 0, -NJM_DEG_ANG(25)},
                 {{0.0F, -300.0F, 100.0F}, 0, NJM_DEG_ANG(25)},
                 {{0.0F, 0.0F, -200.0F}, 0x8000, 0}};
    static const struct angles straight = {0, 0, 0};
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F};
    int i;

    for (i = 0; i < 7; i++) {
        NJS_POINT3 to = cases[i].to;

        begin(1);
        egg_hornet_missile_create(&from, &to, &straight, 0);
        step(1, 1);
        CHECK_NEAR(CHILD(1)->ang.y & 0xffff, cases[i].yaw, 2.0F);
        CHECK_NEAR(CHILD(1)->ang.x, cases[i].pitch, 2.0F);
        CHECK_AT(drawn_at, CHILD(1)->pos.x, CHILD(1)->pos.y, CHILD(1)->pos.z);
        CHECK_NEAR(nose_at.y - drawn_at.y, -njSin(cases[i].pitch), 1e-3F);
    }
}

TEST(without_a_task_no_volley_comes)
{
    struct volley volley = {0};

    begin(1);
    no_tasks = TRUE;
    egg_hornet_volley_create(&volley);
    CHECK_INT(made, 1);
}
