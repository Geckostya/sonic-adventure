/* modules/b_egm1/ground.c: the Egg Hornet's shadow, and the dust and the
 * clods his landing throws up */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm1/ground.c"

#define CHILD_FLAGS (flags & TASK_WORK)
#include "modules/b_egm1/hornet.h"

static struct motion_entry entries[2];
static NJS_ACTION actions[2];
static int posed, shadows, puffs, clods_drawn, places;
static NJS_POINT3 puff_at, shadow_at, clod_at, clod_up;
static NJS_VECTOR puff_speed;
static Float puff_scale;
static NJS_OBJECT *clod_drawn;
static Bool unposed;

void egg_hornet_place(struct task *task)
{
    CHECK_PTR(task, &boss);
    njTranslateV(NULL, &boss_body.pos);
    places++;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK_PTR(action, &actions[1]);
    CHECK_FLOAT(frame, 12.0F);
    CHECK_INT((int)node, 15);
    CHECK_PTR(out, NULL);
    posed++;
    return TRUE;
}

/* node n lies n + 1 above the matrix it is posed in */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    if (unposed) {
        return FALSE;
    }
    njGetMatrix(out);
    (*out)[13] += (Float)node + 1.0F;
    return TRUE;
}

void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    p->x = (*m)[12];
    p->y = (*m)[13];
    p->z = (*m)[14];
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK_PTR(work, &boss_body);
    CHECK_FLOAT(scale, 16.0F);
    shadow_at = work->pos;
    shadows++;
    return 0.0F;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    puff_at = *pos;
    puff_speed = *speed;
    puff_scale = scale;
    puffs++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm1tsuchi_texlist);
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    clod_drawn = object;
    clod_at = placed(0.0F, 0.0F, 0.0F);
    clod_up = placed(0.0F, 1.0F, 0.0F);
    clods_drawn++;
}

static void begin(void)
{
    hornet_begin(FLIGHT_STUCK);
    entries[1].action = &actions[1];
    hornet.motion.actions = entries;
    hornet.motion.current = 1;
    hornet.motion.frame = 12.0F;
    unposed = FALSE;
    posed = shadows = puffs = clods_drawn = places = 0;
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

/* ---- his shadow --------------------------------------------------------- */

TEST(a_node_is_placed_by_the_action_he_plays)
{
    NJS_MATRIX matrix;

    begin();
    njTranslate(NULL, 1.0F, 2.0F, 3.0F);
    CHECK_INT(egg_hornet_node_matrix(&boss, 5, &matrix), TRUE);
    CHECK_INT(posed, 1);
    CHECK_FLOAT(matrix[13], 8.0F);
    unposed = TRUE;
    CHECK_INT(egg_hornet_node_matrix(&boss, 5, &matrix), FALSE);
}

TEST(his_shadow_falls_under_his_first_node)
{
    begin();
    njTranslate(NULL, 50.0F, 50.0F, 50.0F); /* whatever the view */
    egg_hornet_shadow(&boss);
    CHECK_INT(shadows, 1);
    CHECK_INT(places, 1);
    CHECK_AT(shadow_at, 832.0F, 186.0F, 1000.0F);
    CHECK_AT(boss_body.pos, 832.0F, 185.0F, 1000.0F);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 50.0F, 50.0F, 50.0F);
}

/* ---- the dust ----------------------------------------------------------- */

TEST(a_ring_of_dust_rises_until_told)
{
    static const struct {
        Float share, x, z;
    } cases[] = {{0.5F, 44.0F, 0.0F},
                 {0.75F, 0.0F, 44.0F},
                 {0.0F, -44.0F, 0.0F},
                 {0.25F, 0.0F, -44.0F}};
    NJS_POINT3 center = {10.0F, 20.0F, 30.0F};
    int i;

    begin();
    dust_ring_create(&center);
    center.x = 1000.0F; /* it keeps its own */
    for (i = 0; i < 4; i++) {
        roll_all(cases[i].share);
        step(0, 1);
        CHECK_INT(puffs, i + 1);
        CHECK_AT(puff_at, 10.0F + cases[i].x, 20.0F, 30.0F + cases[i].z);
        CHECK_AT(puff_speed, 0.0F, 0.6F, 0.0F);
        CHECK_FLOAT(puff_scale, 3.0F);
    }
    dust_ring_set_mode(GROUND_OFF);
    CHECK_INT(killed, 0);
    step(0, 1);
    CHECK_INT(killed, 1);
    CHECK_INT(puffs, 4);
    no_tasks = TRUE;
    dust_ring_create(&center);
    CHECK_INT(made, 1);
}

TEST(he_lands_with_four_puffs)
{
    NJS_POINT3 center = {10.0F, 20.0F, 30.0F};

    begin();
    rolls[0] = rolls[1] = rolls[2] = 0.0F;
    rolls[3] = 0.75F;
    roll = 0;
    landing_puffs(&center);
    CHECK_INT(puffs, 4);
    CHECK_AT(puff_at, 10.0F, 20.0F, 42.0F);
    CHECK_AT(puff_speed, 0.0F, 0.8F, 0.0F);
    CHECK_FLOAT(puff_scale, 20.0F);
}

/* ---- the clods ---------------------------------------------------------- */

TEST(clods_fly_out_every_second_step_in_three_sizes)
{
    static const struct {
        Float scale, rise, radius;
    } sizes[] = {{0.6F, 0.8F, 36.8F}, {1.0F, 0.7F, 32.0F}, {0.5F, 1.0F, 40.0F}};
    NJS_POINT3 origin = {10.0F, 20.0F, 30.0F};
    int i;

    begin();
    clods_create(&origin);
    origin.y = 1000.0F;
    for (i = 0; i < 6; i++) {
        struct clod *clod;

        step(0, 1);
        CHECK_INT(made, 1 + i);
        step(0, 1);
        CHECK_INT(made, 2 + i);
        clod = children[1 + i].task.extra;
        CHECK_AT(CHILD(1 + i)->pos, 10.0F + sizes[i % 3].radius, 20.0F, 30.0F);
        CHECK_AT(clod->speed, 1.0F, sizes[i % 3].rise, 0.0F);
        CHECK_FLOAT(clod->scale, sizes[i % 3].scale);
        CHECK_PTR(clod->object, &clod_a_object); /* the other never comes */
        CHECK_PTR(clod->texlist, &egm1tsuchi_texlist);
    }
    clods_set_mode(GROUND_OFF);
    step(0, 1);
    CHECK_INT(killed, 1);
    CHECK_INT(made, 7);
    no_tasks = TRUE;
    clods_create(&origin);
    CHECK_INT(made, 7);
}

TEST(a_clod_takes_a_random_way_and_spin)
{
    NJS_POINT3 origin = {0.0F, 20.0F, 0.0F};
    struct clod *clod;

    begin();
    clods_create(&origin);
    roll_all(0.75F);
    step(0, 2);
    clod = children[1].task.extra;
    CHECK_AT(CHILD(1)->pos, 0.0F, 20.0F, 36.8F);
    CHECK_AT(clod->speed, 0.0F, 0.8F, 1.0F);
    CHECK_INT(clod->spin.x, NJM_DEG_ANG(2));
    CHECK_INT(clod->spin.y, NJM_DEG_ANG(2));
    CHECK_INT(clod->spin.z, NJM_DEG_ANG(2));
    CHECK_INT(CHILD(1)->ang.x, 0x4000);
    CHECK_INT(CHILD(1)->ang.y, 0x4000);
    CHECK_INT(CHILD(1)->ang.z, 0x4000);
}

TEST(a_clod_falls_to_the_worlds_floor)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    struct clod *clod;

    begin();
    clods_create(&origin);
    step(0, 2);
    clod = children[1].task.extra;
    clod->spin.x = 1;
    clod->spin.y = 2;
    clod->spin.z = 0x4000;
    clod->scale = 0.5F;
    step(1, 1);
    CHECK_AT(CHILD(1)->pos, 37.8F, 0.8F, 0.0F);
    CHECK_NEAR(clod->speed.y, 0.7F, 1e-5F);
    CHECK_INT(CHILD(1)->ang.x, 1);
    CHECK_INT(CHILD(1)->ang.y, 2);
    CHECK_INT(CHILD(1)->ang.z, 0x4000);
    CHECK_INT(clods_drawn, 1);
    CHECK_PTR(clod_drawn, &clod_a_object);
    CHECK_AT(clod_at, 37.8F, 0.8F, 0.0F);
    CHECK_AT(clod_up, 37.3F, 0.8F, 0.0F);
    step(1, 15);
    CHECK_INT(killed, 0);
    CHECK_INT(clods_drawn, 16);
    step(1, 2);
    CHECK_INT(killed, 1);
}
