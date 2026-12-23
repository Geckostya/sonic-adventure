/* modules/b_egm2/cars.c: the parked cars: what sets them off, their blast,
 * and the pieces that fly from them */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm2/cars.c"

#include "modules/b_egm2/walker.h"

static struct collision_work toucher;
static int trees, pieces_drawn;
static NJS_POINT3 at, ahead;
static NJS_OBJECT *piece_drawn;
static Float piece_alpha;

static void look(void)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, one = {0.0F, 0.0F, 1.0F};

    njCalcPoint(NULL, &origin, &at);
    njCalcPoint(NULL, &one, &ahead);
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm2_car_texlist);
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &egm2_car_object);
    look();
    trees++;
}

void njDrawObject(NJS_OBJECT *object)
{
    look();
    piece_drawn = object;
    pieces_drawn++;
}

void draw_translucent(Float alpha)
{
    piece_alpha = alpha;
}

static void begin(void)
{
    walker_begin(EGG_WALKER_WALK);
    memset(&toucher, 0, sizeof toucher);
    trees = pieces_drawn = 0;
    frame_step = 0;
    egm2_cars_create();
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

/* the first car meets a record of the kind */
static void hit(int kind)
{
    toucher.kind = (Uint16)kind;
    children[0].collision.flags = COLLISION_HIT;
    children[0].shapes[0].hit = &toucher;
}

TEST(three_cars_are_parked)
{
    int i;

    begin();
    CHECK_INT(made, 3);
    for (i = 0; i < 3; i++) {
        CHECK_FLOAT(CHILD(i)->pos.x, egm2_car_spots[i].pos.x);
        CHECK_FLOAT(CHILD(i)->pos.y, -2.5F);
        CHECK_FLOAT(CHILD(i)->pos.z, egm2_car_spots[i].pos.z);
        CHECK_INT(children[i].collision.kind, COLLISION_OBJECT_MUTUAL);
        CHECK_FLOAT(children[i].collision.radius, 40.0F);
        step(i, 1);
        CHECK_INT(CHILD(i)->mode, CAR_PARKED);
        CHECK_FLOAT(children[i].shapes[1].radius, 10.0F);
        CHECK_FLOAT(at.x, egm2_car_spots[i].pos.x);
        CHECK_NEAR(ahead.x - at.x, i < 2 ? 1.0F : -1.0F, 1e-3F);
    }
    CHECK_INT(registered, 3);
    CHECK_INT(trees, 3);
    frame_step = 1;
    step(0, 1);
    CHECK_INT(trees, 3);
    no_tasks = TRUE;
    egm2_cars_create();
    CHECK_INT(made, 3);
}

TEST(only_the_boss_and_his_attacks_set_one_off)
{
    static const struct {
        int kind;
        Bool off;
    } cases[] = {{COLLISION_ENEMY, TRUE},
                 {COLLISION_ITEM, TRUE},
                 {COLLISION_PLAYER, FALSE},
                 {COLLISION_OBJECT_MUTUAL, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        hit(cases[i].kind);
        step(0, 1);
        CHECK_INT(CHILD(0)->mode, cases[i].off ? CAR_HIT : CAR_PARKED);
    }
    begin();
    hit(COLLISION_ENEMY);
    children[0].collision.flags = 0;
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, CAR_PARKED);
    hit(COLLISION_ENEMY);
    children[0].shapes[0].hit = NULL;
    children[0].shapes[1].hit = &toucher; /* its second shape doesn't count */
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, CAR_PARKED);
}

TEST(a_hit_car_blows_up_and_then_breaks)
{
    int i;

    begin();
    hit(COLLISION_ENEMY);
    step(0, 32);
    CHECK_INT(blasts, 0);
    CHECK_LOG("");
    step(0, 1);
    CHECK_INT(blasts, 1);
    CHECK_LOG("sound 1db;");
    CHECK_INT(blast.flags, BLAST_COPY_POS | BLAST_HURTS);
    CHECK_FLOAT(blast_pos.x, -505.0F);
    CHECK_INT(blast.beam_end, 0);
    CHECK_INT(blast.grow_start, 0);
    CHECK_INT(blast.grow_end, 20);
    CHECK_INT(blast.fade_start, 40);
    CHECK_INT(blast.end, 60);
    CHECK_FLOAT(blast.size, 25.0F);
    step(0, 30);
    CHECK_INT(killed, 0);
    CHECK_INT(made, 3);
    step(0, 1);
    CHECK_INT(killed, 1);
    CHECK_INT(blasts, 1);
    CHECK_INT(made, 9);
    for (i = 0; i < 6; i++) {
        struct egm2_debris *debris = children[3 + i].task.extra;

        CHECK_INT(debris->piece, i);
        CHECK_NEAR(CHILD(3 + i)->pos.z, 1110.0F, 1e-3F);
        CHECK_INT(CHILD(3 + i)->ang.y, 0);
        step(3 + i, 1);
        CHECK_PTR(piece_drawn, egm2_car_pieces[i].object);
    }
    CHECK_INT(pieces_drawn, 6);
}

TEST(pieces_scatter_at_random)
{
    static const struct {
        Float share, off, across, up;
        int spin;
    } cases[] = {{0.0F, -5.0F, -1.0F, 0.0F, 0}, {0.75F, 2.5F, 0.5F, 1.5F, 136}};
    NJS_POINT3 from = {10.0F, 20.0F, 30.0F};
    int i;

    for (i = 0; i < 2; i++) {
        struct egm2_debris *debris;

        begin();
        roll_all(cases[i].share);
        egm2_car_break(&from);
        debris = children[8].task.extra;
        CHECK_NEAR(CHILD(8)->pos.x, 10.0F + cases[i].off, 1e-3F);
        CHECK_NEAR(CHILD(8)->pos.y, 20.0F + cases[i].off, 1e-3F);
        CHECK_NEAR(CHILD(8)->pos.z, 30.0F + cases[i].off, 1e-3F);
        CHECK_NEAR(debris->speed.x, cases[i].across, 1e-3F);
        CHECK_NEAR(debris->speed.y, cases[i].up, 1e-3F);
        CHECK_NEAR(debris->speed.z, cases[i].across, 1e-3F);
        CHECK_INT(debris->spin_x, cases[i].spin);
        CHECK_INT(debris->spin_y, cases[i].spin);
        CHECK_INT(debris->spin_z, cases[i].spin);
        CHECK_FLOAT(debris->alpha, 1.0F);
    }
    CHECK_FLOAT(from.x, 10.0F);
}

TEST(a_piece_falls_and_bounces)
{
    NJS_POINT3 from = {0.0F, 1.0F, 0.0F};
    struct egm2_debris *debris;

    begin();
    egm2_debris_create(&from, 0x100, 2);
    debris = children[3].task.extra;
    CHECK_INT(CHILD(3)->ang.y, 0x100);
    debris->speed.x = 0.25F;
    debris->speed.y = -0.6F;
    debris->speed.z = -0.5F;
    debris->spin_x = 1;
    debris->spin_y = 2;
    debris->spin_z = 3;
    step(3, 1);
    CHECK_NEAR(CHILD(3)->pos.x, 0.25F, 1e-5F);
    CHECK_NEAR(CHILD(3)->pos.y, 0.4F, 1e-5F);
    CHECK_NEAR(CHILD(3)->pos.z, -0.5F, 1e-5F);
    CHECK_NEAR(debris->speed.y, -0.62722F, 1e-4F);
    CHECK_INT(CHILD(3)->ang.x, 1);
    CHECK_INT(CHILD(3)->ang.y, 0x102);
    CHECK_INT(CHILD(3)->ang.z, 3);
    CHECK_NEAR(piece_alpha, 0.993F, 1e-5F);
    CHECK_NEAR(at.x, 0.25F, 1e-5F);
    step(3, 1);
    CHECK_FLOAT(CHILD(3)->pos.y, 0.0F);
    CHECK_NEAR(debris->speed.y, 0.52355F, 1e-4F); /* 0.8 of it, upward */
}

TEST(a_piece_goes_long_after_it_has_faded)
{
    begin();
    egm2_debris_create(&hero.pos, 0, 0);
    step(3, 142);
    CHECK(piece_alpha > 0.0F);
    step(3, 1);
    CHECK(piece_alpha < 0.0F);
    step(3, 142);
    CHECK_INT(killed, 0);
    step(3, 1);
    CHECK_INT(killed, 1);
    CHECK_INT(pieces_drawn, 286);
    frame_step = 1;
    egm2_debris_draw(&children[3].task);
    CHECK_INT(pieces_drawn, 286);
}

TEST(a_piece_needs_a_number_a_task_and_memory)
{
    begin();
    egm2_debris_create(&hero.pos, 0, PIECES);
    CHECK_INT(made, 3);
    no_memory = TRUE;
    egm2_debris_create(&hero.pos, 0, 0);
    CHECK_INT(killed, 1);
    CHECK_PTR(children[3].task.extra, NULL);
    no_tasks = TRUE;
    egm2_debris_create(&hero.pos, 0, 0);
    CHECK_INT(made, 4);
}
