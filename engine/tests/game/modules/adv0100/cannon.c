/* modules/adv0100/cannon.c: the cannon's load, aim, shot and recoil, its
 * settings, and what the set editor shows of them */
#include "check.h"

#include "adv0100/cannon.c"

#define CHILD_SHAPES 16
#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CANNON(&children[0].task)
#define TASK (&children[0].task)
#define SETTING (&IT->settings->setting[0])
#define BARREL (IT->object->child)
#define HATCH (BARREL->child)
#define RECOILER (HATCH->sibling)

static NJS_MATRIX stack[16];
static NJS_OBJECT barrel, hatch, recoiler;
static struct task_work heroes[2];
static Bool leaves, editing;
static int players, nearest, character, stilled, flung, blasts, whistles;
static int trees, glows, lines, freed, labels, sized;
static Float fling_speed[2];
static NJS_VECTOR fling_line[2];
static NJS_POINT3 drawn_at, drawn_side, first_line, last_line;
static Uint32 first_color, second_color;

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    freed++;
}

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

int player_count(void)
{
    return players;
}

int player_nearest(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &IT->pos);
    return nearest;
}

int get_character(void)
{
    return character;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(mode, PLAYER_MODE_STILL);
    stilled |= 1 << player;
}

void player_fling(Uint8 player, Float speed, NJS_VECTOR *line)
{
    fling_speed[player] = speed;
    fling_line[player] = *line;
    flung |= 1 << player;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_BLAST);
    CHECK_INT(id + priority + volume, 0);
    blasts++;
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(se, 557);
    CHECK_INT(id, (int)(size_t)CHILD(1));
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    whistles++;
    return 0;
}

void dust_create_glow(struct dust_params *params)
{
    CHECK_PTR(params, &cannon_glow);
    glows++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, IT->object);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void njDrawLine3D(NJS_POINT3COL *line, Int count, Uint32 attr)
{
    CHECK_INT(count, 1);
    CHECK_INT((int)attr, 0);
    CHECK_INT(line->num, 2);
    if (!lines++) {
        first_line = placed(line->p[1].x, line->p[1].y, line->p[1].z);
        first_color = line->col[1].color;
    } else if (lines == 2) {
        second_color = line->col[1].color;
        CHECK_INT((int)line->col[0].color, (int)first_color);
    }
    last_line = line->p[0];
}

void njPrintSize(Uint16 size)
{
    CHECK_INT(size, 16);
    sized++;
}

void njPrintC(Int loc, const char *text)
{
    static const char *const texts[4] = {"< GYOUKAKU >", "< HOUGAKU >",
                                         "< TAIHO ID >", "< SHOSOKUDO >"};

    CHECK_INT(loc, EDITOR_LABEL(EDITOR_ROW_ANG_X + (labels % 4)));
    CHECK_STR(text, texts[labels % 4]);
    labels++;
}

/* a cannon at 100, 200, 300, not yet stepped, that fires at an elevation and
 * a heading at 2 a step, and players far off */
static void place(Angle elevation, Angle heading)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(heroes, 0, sizeof heroes);
    memset(&pad_records[1], 0, sizeof pad_records[1]);
    pad_records[1].on = 0;
    leaves = editing = FALSE;
    players = 1;
    character = CHARACTER_SONIC;
    nearest = stilled = flung = blasts = whistles = 0;
    trees = glows = lines = freed = labels = sized = 0;
    cannon_object.child = &barrel;
    barrel.child = &hatch;
    hatch.sibling = &recoiler;
    barrel.ang[0] = hatch.ang[0] = 5;
    for (i = 0; i < 2; i++) {
        player_work[i] = &heroes[i];
    }
    task_create(TASK_WORK, 2, egg_carrier_cannon_step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->ang.x = elevation;
    IT->ang.y = heading;
    IT->scl.x = 2.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void begin(int mode)
{
    place(0x1000, 0x4000);
    run(1);
    CHECK_INT(IT->mode, CANNON_WAIT);
    IT->mode = (Sint8)mode;
}

/* a player stands off the cannon's base */
static void stand(int player, Float x, Float y, Float z)
{
    heroes[player].pos.x = 100.0F + x;
    heroes[player].pos.y = 200.0F + y;
    heroes[player].pos.z = 300.0F + z;
}

/* ---- its start and its end ----------------------------------------------- */

TEST(the_cannon_starts_with_its_own_tree)
{
    place(0x11000, 0x24000); /* 16 bits of each */
    IT->ang.z = 5;
    run(1);
    CHECK(IT->object != &cannon_object);
    CHECK(BARREL != &barrel);
    CHECK(HATCH != &hatch);
    CHECK(RECOILER != &recoiler);
    CHECK_PTR(IT->object->sibling, NULL);
    CHECK_PTR(RECOILER->sibling, NULL);
    CHECK_INT(records, 5);
    CHECK_INT(BARREL->ang[0], 0);
    CHECK_INT(HATCH->ang[0], 0);
    CHECK_INT(barrel.ang[0], 5);
    CHECK_INT(SETTING->elevation, 0x1000);
    CHECK_INT(SETTING->heading, 0x4000);
    CHECK_FLOAT(SETTING->speed, 2.0F);
    CHECK_INT(IT->ang.x, 0);
    CHECK_INT(IT->ang.y, 0x4000);
    CHECK_INT(IT->ang.z, 0);
    CHECK_FLOAT(IT->scl.x, 0.0F);
    CHECK_INT(children[0].collision.count, 11);
    TASK->destructor(TASK);
    CHECK_INT(freed, 5);
}

TEST(a_speed_below_0_is_0)
{
    place(0, 0);
    IT->scl.x = -3.0F;
    run(1);
    CHECK_FLOAT(SETTING->speed, 0.0F);
}

TEST(a_preset_goes_by_its_id)
{
    static const struct {
        int id, heading, elevation;
        Float speed;
        int last;
    } cases[] = {{2, 0, 0x1000, 2.0F, 0},
                 {5, 0x8000, 0x2000, 3.0F, 1},
                 {3, 0, 0, 0.0F, 2},
                 {-1, 0, 0, 0.0F, 2}};
    int i;

    for (i = 0; i < 4; i++) {
        place(0x100, 0x200);
        IT->ang.z = cases[i].id;
        run(1);
        CHECK_INT(IT->settings->setting[1].heading, cases[i].heading);
        CHECK_INT(IT->settings->setting[1].elevation, cases[i].elevation);
        CHECK_FLOAT(IT->settings->setting[1].speed, cases[i].speed);
        CHECK_INT(IT->settings->unk_18, cases[i].last);
        CHECK_INT(SETTING->heading, 0x200);
    }
}

/* ---- its wait ------------------------------------------------------------ */

TEST(a_waiting_cannon_opens_for_sonic)
{
    static const struct {
        Float x, y;
        int character, mode;
        Bool opens, solid;
    } cases[] = {
        {8.9F, 10.0F, CHARACTER_SONIC, CANNON_LOAD, FALSE, FALSE},
        {8.9F, 10.0F, CHARACTER_TAILS, CANNON_WAIT, FALSE, FALSE},
        {9.0F, 10.0F, CHARACTER_SONIC, CANNON_WAIT, TRUE, TRUE},
        {0.0F, 0.0F, CHARACTER_SONIC, CANNON_WAIT, TRUE, TRUE},
        {0.0F, 24.0F, CHARACTER_SONIC, CANNON_WAIT, TRUE, TRUE},
        {0.0F, 23.9F, CHARACTER_SONIC, CANNON_LOAD, FALSE, FALSE},
        {39.9F, 900.0F, CHARACTER_SONIC, CANNON_WAIT, TRUE, TRUE},
        {39.9F, 0.0F, CHARACTER_AMY, CANNON_WAIT, FALSE, TRUE},
    };
    int i;

    for (i = 0; i < 8; i++) {
        begin(CANNON_WAIT);
        nearest = 1;
        stand(1, 0.0F, cases[i].y, -cases[i].x);
        character = cases[i].character;
        HATCH->ang[0] = 0x1000;
        IT->held = 3;
        run(1);
        CHECK_INT(IT->mode, cases[i].mode);
        CHECK_INT(HATCH->ang[0], cases[i].opens ? 0x1200 : 0x1000);
        CHECK_INT(registered, cases[i].solid);
        CHECK_INT(IT->held, cases[i].mode == CANNON_LOAD ? 0 : 3);
    }
}

TEST(the_hatch_stops_open_and_shut)
{
    begin(CANNON_WAIT);
    stand(0, 20.0F, 0.0F, 0.0F);
    run(39);
    CHECK_INT(HATCH->ang[0], 39 * 0x200);
    run(5);
    CHECK_INT(HATCH->ang[0], 0x5000);
    stand(0, 40.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(HATCH->ang[0], 0x4e00);
    run(50);
    CHECK_INT(HATCH->ang[0], 0);
    CHECK_INT(registered, 44);
}

TEST(a_waiting_cannon_turns_back_the_short_way)
{
    static const struct {
        Angle from, to;
    } cases[] = {{0x4000, 0x4000}, {0x3f01, 0x4000}, {0x3f00, 0x4000},
                 {0x3e00, 0x3f00}, {0x40ff, 0x4000}, {0x4100, 0x4000},
                 {0x4200, 0x4100}, {0xc000, 0xbf00}, {0xc001, 0xc101},
                 {0xc100, 0xc200}};
    int i;

    for (i = 0; i < 10; i++) {
        begin(CANNON_WAIT);
        IT->ang.y = cases[i].from;
        BARREL->ang[0] = 0x200;
        run(1);
        CHECK_INT(IT->ang.y, cases[i].to);
        CHECK_INT(BARREL->ang[0], 0x80);
        run(1);
        CHECK_INT(BARREL->ang[0], 0);
    }
}

/* ---- its load and its aim ------------------------------------------------ */

TEST(the_cannon_holds_each_player_inside)
{
    begin(CANNON_LOAD);
    IT->held = 0;
    HATCH->ang[0] = 0x5000;
    players = 2;
    stand(0, 3.0F, 10.0F, -4.0F);
    stand(1, 9.0F, 10.0F, 0.0F);
    run(1);
    CHECK_INT(IT->held, 1);
    CHECK_INT(stilled, 1);
    CHECK_FLOAT(heroes[0].pos.x, 100.0F);
    CHECK_FLOAT(heroes[0].pos.y, 224.0F);
    CHECK_FLOAT(heroes[0].pos.z, 300.0F);
    CHECK_FLOAT(heroes[1].pos.x, 109.0F);
    CHECK_INT(HATCH->ang[0], 0x5000 - 64);
    CHECK_INT(registered, 1);
    stilled = 0;
    stand(1, 0.0F, 0.0F, 0.0F); /* at the base, not in it */
    run(1);
    CHECK_INT(IT->held, 1);
    stand(1, 0.0F, 1.0F, 0.0F);
    stand(0, 0.0F, 1.0F, 0.0F);
    run(1);
    CHECK_INT(IT->held, 3);
    CHECK_INT(stilled, 2); /* player 0 is held once */
    CHECK_FLOAT(heroes[0].pos.y, 201.0F);
}

TEST(the_hatch_slams_faster_and_faster)
{
    int count = 0;

    begin(CANNON_LOAD);
    HATCH->ang[0] = 0x5000;
    while (IT->mode == CANNON_LOAD) {
        CHECK(count++ < 100);
        run(1);
    }
    CHECK_INT(count, 20);
    CHECK_INT(IT->mode, CANNON_AIM);
    CHECK_INT(HATCH->ang[0], 0);
    CHECK_INT(blasts, 0);
}

TEST(the_barrel_rises_to_fire)
{
    begin(CANNON_AIM);
    run(10);
    CHECK_INT(BARREL->ang[0], 0xf00);
    CHECK_INT(blasts, 0);
    CHECK_INT(registered, 10);
    run(1);
    CHECK_INT(BARREL->ang[0], 0x1000);
    CHECK_INT(blasts, 1);
    CHECK_INT(glows, 1);
    CHECK_INT(IT->mode, CANNON_FIRED);
    CHECK_INT(IT->timer, 0);
    CHECK_INT(registered, 11);
    CHECK_INT(flung, 0); /* it held no one */
    CHECK_INT(made, 1);
}

/* ---- the shot ------------------------------------------------------------ */

TEST(the_cannon_flings_whom_it_holds)
{
    int held;

    for (held = 0; held < 4; held++) {
        begin(CANNON_AIM);
        players = 2;
        SETTING->elevation = 0x2000;
        SETTING->heading = 0x4000; /* out along -x */
        BARREL->ang[0] = 0x2000;
        IT->held = (Uint8)held;
        run(1);
        CHECK_INT(flung, held);
        CHECK_INT(made, 1 + (held & 1) + (held >> 1));
        if (held & 2) {
            CHECK_FLOAT(fling_speed[1], 2.0F);
            CHECK_AT(fling_line[1], -0.70711F, 0.70711F, 0.0F);
        }
        CHECK_AT(cannon_glow.pos, 100.0F - 16.263F, 227.0F + 16.263F, 300.0F);
        CHECK_AT(cannon_glow.speed, -2.1213F, 2.1213F, 0.0F);
        CHECK_FLOAT(RECOILER->pos[2], 4.0F);
    }
    begin(CANNON_AIM); /* a player beyond the count is left */
    BARREL->ang[0] = 0x1000;
    IT->held = 2;
    SETTING->heading = 0;
    run(1);
    CHECK_INT(flung, 0);
    CHECK_NEAR(cannon_glow.speed.z, -3.0F * 0.92388F, 1e-3F);
}

TEST(the_fired_cannon_waits_61_steps)
{
    begin(CANNON_FIRED);
    IT->timer = 0;
    RECOILER->pos[2] = 4.0F;
    run(1);
    CHECK_NEAR(RECOILER->pos[2], 3.6F, 1e-5F);
    CHECK_INT(registered, 0);
    run(8);
    CHECK_INT(registered, 0);
    run(2);
    CHECK_FLOAT(RECOILER->pos[2], 0.0F);
    CHECK(registered > 0); /* solid once it's back */
    run(50);
    CHECK_INT(IT->mode, CANNON_FIRED);
    run(1);
    CHECK_INT(IT->mode, CANNON_WAIT);
}

TEST(a_shot_follows_player_0_to_the_ground)
{
    static const int grounds[2] = {PLAYER_ON_LAND, PLAYER_ON_TASK};
    int i;

    for (i = 0; i < 2; i++) {
        begin(CANNON_FIRED);
        task_create(TASK_WORK, 3, cannon_shot_step);
        stand(0, 1.0F, 2.0F, 3.0F);
        heroes[0].flags = (Sint16)grounds[i]; /* not yet minded */
        STEP_CHILD(1);
        CHECK_INT(killed, 0);
        CHECK_INT(registered, 1);
        CHECK_INT(whistles, 0);
        CHECK_FLOAT(children[1].collision.radius, 40.0F);
        CHECK_INT(children[1].collision.kind, COLLISION_OBJECT_MUTUAL);
        CHECK_FLOAT(CHILD(1)->pos.y, 202.0F);
        heroes[0].flags = 0;
        stand(0, 1.0F, 9.0F, 3.0F);
        STEP_CHILD(1);
        CHECK_FLOAT(CHILD(1)->pos.x, 101.0F);
        CHECK_FLOAT(CHILD(1)->pos.y, 209.0F);
        CHECK_FLOAT(CHILD(1)->pos.z, 303.0F);
        CHECK_INT(whistles, 1);
        CHECK_INT(registered, 2);
        heroes[0].flags = (Sint16)grounds[i];
        STEP_CHILD(1);
        CHECK_INT(killed, 1);
        CHECK_INT(registered, 2);
    }
}

/* ---- its draw, and the set editor ---------------------------------------- */

TEST(the_cannon_draws_at_its_heading)
{
    begin(CANNON_WAIT);
    run(1);
    CHECK_INT(trees, 1);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    leaves = TRUE;
    run(1);
    CHECK_INT(trees, 1);
    TASK->draw(TASK);
    CHECK_INT(trees, 2);
}

TEST(the_editor_draws_the_path)
{
    place(0, 0x4000);
    editing = TRUE;
    IT->scl.x = 0.0F;
    run(1);
    CHECK_INT(IT->mode, CANNON_EDIT);
    CHECK_PTR(IT->collision, NULL);
    CHECK_INT(IT->ang.y, 0x4000);
    IT->scl.x = 2.0F; /* it follows the placement */
    IT->ang.x = 0x4000;
    run(1);
    CHECK_INT(BARREL->ang[0], 0x4000);
    CHECK_INT(trees, 2);
    CHECK_NEAR(first_line.y, 201.92F, 1e-3F);
    lines = 0;
    IT->ang.x = 0;
    IT->timer = 0;
    run(1);
    CHECK_AT(first_line, 98.0F, 199.92F, 300.0F);
    CHECK_INT(lines, 72); /* until one starts 200 down */
    CHECK_NEAR(last_line.y, -204.48F, 1e-2F);
    CHECK_NEAR(last_line.z, -142.0F, 1e-2F);
    CHECK_INT((int)first_color, (int)0xffff1000);
    CHECK_INT((int)second_color, (int)0xffff2000);
    lines = 0;
    run(2);
    CHECK_INT(IT->timer, 3);
    lines = 0;
    run(1); /* each climb starts a point on */
    CHECK_INT((int)first_color, (int)0xffff0000);
    CHECK_INT((int)second_color, (int)0xffff1000);
}

TEST(x_and_y_of_pad_1_hide_the_labels)
{
    static const struct {
        Uint32 on;
        int labels;
    } cases[] = {
        {0, 4}, {PDD_DGT_TX, 4}, {PDD_DGT_TY, 4}, {PDD_DGT_TX | PDD_DGT_TY, 0}};
    int i;

    for (i = 0; i < 4; i++) {
        place(0, 0);
        editing = TRUE;
        pad_records[1].on = cases[i].on;
        run(2);
        CHECK_INT(labels, cases[i].labels);
        CHECK_INT(sized, 1);
    }
}
