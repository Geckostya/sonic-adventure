/* src/object/level_item.c: the upgrades and lures on their stands */
#include <stdlib.h>

/* rand gives the numbers the test lines up, over and over */
static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "object/level_item.c"
#undef rand

#include "fakes/xmtrx.h"

#define DEPTH 4 /* of the matrix stack in each case */

static NJS_MATRIX stack[8];
static struct task task;
static struct task_work work, player;
static struct level_item_extra extra;
static struct collision_work record, hit;
static struct player sonic;
static NJS_MODEL light_model, wave_model;
static NJS_MATERIAL light_material, wave_material;
static NJS_MOTION wave_motion;
static Bool far_off, editing, in_view, no_flags;
static int blocks, kills, draws, registers, sounds, saves, pages_shown;
static int runs, ends, loaded, starts, child_steps;
static int look_sets, look_clears;
static int character, stage, time_now;
static char **pages_given;
static Bool flags[600];

Bool placement_far_from_camera(struct task *asked)
{
    return far_off;
}

Bool placement_editing(struct task *asked)
{
    return editing;
}

void placement_kill(struct task *dead)
{
    kills++;
}

void task_step_children(struct task *parent)
{
    child_steps++;
}

/* the set editor's notes */
static struct {
    Int at;
    const char *text;
} notes[4];
static int note_count;

void njPrintC(Int at, const char *text)
{
    notes[note_count & 3].at = at;
    notes[note_count++ & 3].text = text;
}

static int presents;

void present_read(struct task *owner, void *block, Uint32 bytes)
{
    CHECK_PTR(owner, &task);
    CHECK_PTR(block, extra.item);
    CHECK_INT(bytes, sizeof(struct level_item));
    presents++;
}

void *heap_alloc(int size)
{
    void *block = malloc((size_t)size);

    memset(block, 0xff, (size_t)size);
    blocks++;
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

void collision_init(struct task *owner, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, level_item_shape);
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(unused, 1);
    CHECK_INT(count, 1);
    owner->work->collision = &record;
}

void collision_register(struct task_work *entered)
{
    registers++;
}

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)((stage << 8) | 3);
}

int play_time_get(void)
{
    return time_now;
}

Bool event_flag_check(int flag)
{
    CHECK(flag > 0 && flag < 600);
    return flags[flag];
}

void event_flag_set(int flag)
{
    flags[flag] = TRUE;
}

struct player *player_get(Uint8 slot)
{
    CHECK_INT(slot, 0);
    return &sonic;
}

void player_event_run(Uint8 slot, Float x, Float z)
{
    CHECK_INT(slot, 0);
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(z, 10.0F);
    runs++;
}

void player_event_end(Uint8 slot)
{
    CHECK_INT(slot, 0);
    CHECK_INT(starts, 0);
    ends++;
}

void event_load(int number)
{
    loaded = number;
}

void event_start(void)
{
    CHECK(loaded != 0);
    starts++;
}

int save_write(void)
{
    saves++;
    return 0;
}

void bitmap_show_pages(char **pages)
{
    pages_given = pages;
    pages_shown++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_ITEM);
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sounds++;
    return 0;
}

void player_set_look_point(Uint8 slot, NJS_POINT3 *pos)
{
    CHECK_INT(slot, 0);
    CHECK_PTR(pos, &extra.item->pos);
    look_sets++;
}

void player_clear_look(Uint8 slot)
{
    CHECK_INT(slot, 0);
    look_clears++;
}

static int glints;
static NJS_POINT3 glint_at;
static Float glint_size, glint_rate;

void sparkle_create_glint(NJS_POINT3 *pos, Float size, Float rate)
{
    glint_at = *pos;
    glint_size = size;
    glint_rate = rate;
    glints++;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 20.0F);
    CHECK_FLOAT(z, 10.0F);
    CHECK_FLOAT(radius, 20.0F);
    return in_view;
}

static struct draw {
    const void *what;
    const NJS_TEXLIST *texlist;
    NJS_POINT3 at;
    NJS_VECTOR z;
    Float alpha, green, blue, frame;
} drawn[32];
static const NJS_TEXLIST *texlist_now;
static Float alpha_now, green_now, blue_now;

static struct draw *draw_note(const void *what)
{
    struct draw *draw = &drawn[draws++ & 31];
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};

    draw->what = what;
    draw->texlist = texlist_now;
    draw->alpha = alpha_now;
    draw->green = green_now;
    draw->blue = blue_now;
    njCalcPoint(NULL, &zero, &draw->at);
    njCalcVector(NULL, &z, &draw->z);
    return draw;
}

void draw_tree(NJS_OBJECT *object)
{
    draw_note(object);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    draw_note(action)->frame = frame;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    struct draw *draw = draw_note(sprite);

    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE);
    draw->at = sprite->p;
    draw->frame = (Float)n;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist_now = list;
    return 1;
}

Bool texture_set_regular(void)
{
    texlist_now = NULL;
    return TRUE;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, 0.0F);
    alpha_now = alpha;
    green_now = green;
    blue_now = blue;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

/* a stand for kind at 100, 20, 10 in the character's field */
static void setup(int kind, int who, int where)
{
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    memset(&player, 0, sizeof player);
    memset(&record, 0, sizeof record);
    memset(&hit, 0, sizeof hit);
    memset(&sonic, 0, sizeof sonic);
    memset(flags, 0, sizeof flags);
    extra.item = NULL;
    task.work = &work;
    task.extra = &extra;
    work.pos.x = 100.0F;
    work.pos.y = 20.0F;
    work.pos.z = 10.0F;
    work.scl.x = (Float)kind;
    player_work[0] = &player;
    light_model.mats = &light_material;
    wave_model.mats = &wave_material;
    wave_material.attrflags = 0xffffffff;
    level_item_light_object->model = &light_model;
    level_item_wave_object->model = &wave_model;
    level_item_wave_action->motion = &wave_motion;
    wave_motion.nbFrame = 31;
    character = who;
    stage = where;
    far_off = editing = no_flags = FALSE;
    in_view = TRUE;
    blocks = kills = draws = registers = sounds = saves = pages_shown = 0;
    runs = ends = loaded = starts = child_steps = look_sets = 0;
    look_clears = time_now = glints = random_count = 0;
    big_lure_count = 0;
    alpha_now = green_now = blue_now = 0.0F;
    note_count = presents = 0;
    njInitMatrix(stack, 8, 0);
    while (_stack_size_ < DEPTH) {
        njPushMatrix(NULL);
    }
}

static void steps(int count)
{
    while (count-- > 0) {
        level_item_step(&task);
    }
}

TEST(a_stands_start)
{
    int i;

    setup(LEVEL_ITEM_SHOVEL_CLAWS, CHARACTER_KNUCKLES, STAGE_MYSTIC_RUINS);
    work.ang.y = 0x4000;
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    CHECK_INT(blocks, 1);
    CHECK_PTR(task.draw, level_item_draw);
    CHECK_INT(extra.item->kind, LEVEL_ITEM_SHOVEL_CLAWS);
    CHECK_INT(extra.item->time, 0);
    CHECK_INT(extra.item->hint_time, 0);
    CHECK_INT(extra.item->hint_mode, HINT_WAIT);
    CHECK_INT(extra.item->flags, ITEM_SHOWN);
    check_point(&extra.item->pos, 100.0F, 20.0F, 10.0F);
    CHECK_INT(extra.item->ang.y, 0x4000);
    CHECK_INT(wave_material.attrflags,
              ~(Uint32)(NJD_FLAG_CLAMP_U | NJD_FLAG_CLAMP_V));
    for (i = 0; i < WAVES; i++) {
        CHECK_FLOAT(extra.item->wave_frames[i], 0.0F);
        CHECK_FLOAT(extra.item->wave_fades[i], -1.0F);
    }
    task.destructor(&task);
    CHECK_INT(blocks, 0);
    CHECK_PTR(extra.item, NULL);
    task.destructor(&task);
    CHECK_INT(blocks, 0);
}

TEST(a_far_stand_does_nothing)
{
    setup(LEVEL_ITEM_SHOVEL_CLAWS, CHARACTER_KNUCKLES, STAGE_MYSTIC_RUINS);
    far_off = TRUE;
    task.draw = level_item_draw;
    steps(1);
    CHECK_PTR(task.draw, NULL);
    CHECK_INT(work.mode, LEVEL_ITEM_INIT);
    CHECK_INT(blocks, 0);
}

/* each upgrade's character and field. a stand placed for another shows the
 * character's first there, and one with none there ends */
TEST(an_upgrade_and_its_field)
{
    static const struct {
        int placed, who, where, shown, flag;
        Bool ends;
    } stands[] = {
        {0, CHARACTER_SONIC, STAGE_STATION_SQUARE, 0, FLAG_SONIC_CRYSTAL_RING,
         FALSE},
        {1, CHARACTER_SONIC, STAGE_STATION_SQUARE_2, 1, FLAG_SONIC_LIGHT_SHOES,
         FALSE},
        {2, CHARACTER_SONIC, STAGE_MYSTIC_RUINS, 2, FLAG_SONIC_ANCIENT_LIGHT,
         FALSE},
        {3, CHARACTER_TAILS, STAGE_STATION_SQUARE_3, 3, FLAG_TAILS_JET_ANKLET,
         FALSE},
        {4, CHARACTER_TAILS, STAGE_PAST, 4, FLAG_TAILS_RHYTHM_BROOCH, FALSE},
        {5, CHARACTER_KNUCKLES, STAGE_MYSTIC_RUINS, 5,
         FLAG_KNUCKLES_FIGHTING_GLOVES, FALSE},
        {6, CHARACTER_KNUCKLES, STAGE_MYSTIC_RUINS, 6,
         FLAG_KNUCKLES_SHOVEL_CLAWS, FALSE},
        {7, CHARACTER_AMY, STAGE_EGG_CARRIER, 7, FLAG_AMY_LONG_HAMMER, FALSE},
        {8, CHARACTER_AMY, STAGE_MYSTIC_RUINS, 8, FLAG_AMY_WARRIOR_FEATHER,
         FALSE},
        {9, CHARACTER_E102, STAGE_EGG_CARRIER_2, 9, FLAG_E102_LASER, FALSE},
        {10, CHARACTER_E102, STAGE_EGG_CARRIER_3, 10, FLAG_E102_BOOSTER, FALSE},
        {10, CHARACTER_E102, STAGE_EGG_CARRIER_INSIDE, 10, FLAG_E102_BOOSTER,
         FALSE},
        {11, CHARACTER_BIG, STAGE_MYSTIC_RUINS, 11, FLAG_BIG_POWER_ROD, FALSE},
        {12, CHARACTER_BIG, STAGE_MYSTIC_RUINS, 12, FLAG_BIG_LIFE_BELT, FALSE},
        /* another character's */
        {0, CHARACTER_TAILS, STAGE_STATION_SQUARE, 3, FLAG_SONIC_CRYSTAL_RING,
         TRUE},
        /* the character's own, of another field */
        {2, CHARACTER_SONIC, STAGE_STATION_SQUARE, 0, FLAG_SONIC_ANCIENT_LIGHT,
         FALSE},
        {1, CHARACTER_KNUCKLES, STAGE_ICECAP, LEVEL_ITEM_COUNT, 0, TRUE},
    };
    int i;

    for (i = 0; i < (int)(sizeof stands / sizeof stands[0]); i++) {
        if (stands[i].shown == LEVEL_ITEM_COUNT) {
            break; /* its count of lures is a case of its own */
        }
        setup(stands[i].placed, stands[i].who, stands[i].where);
        steps(1);
        CHECK_INT(extra.item->kind, stands[i].shown);
        CHECK_INT(work.mode,
                  stands[i].ends ? LEVEL_ITEM_KILL : LEVEL_ITEM_WAIT);
        /* taken before, it ends */
        setup(stands[i].placed, stands[i].who, stands[i].where);
        flags[stands[i].flag] = TRUE;
        steps(1);
        CHECK_INT(work.mode, LEVEL_ITEM_KILL);
        CHECK_INT(kills, 0);
        steps(1);
        CHECK_INT(kills, 1);
    }
}

TEST(a_kind_past_the_ends_goes_round)
{
    setup(-1, CHARACTER_BIG, STAGE_ICECAP);
    steps(1);
    CHECK_FLOAT(work.scl.x, 17.0F);
    setup(18, CHARACTER_SONIC, STAGE_STATION_SQUARE);
    steps(1);
    CHECK_FLOAT(work.scl.x, 0.0F);
    CHECK_INT(extra.item->kind, 0);
}

/* the lure a stand shows goes by the lures Big has */
TEST(a_lures_stand)
{
    static const int fields[][2] = {
        {STAGE_STATION_SQUARE, FLAG_BIG_LURE_STATION_SQUARE},
        {STAGE_STATION_SQUARE_2, FLAG_BIG_LURE_STATION_SQUARE},
        {STAGE_STATION_SQUARE_3, FLAG_BIG_LURE_STATION_SQUARE},
        {STAGE_MYSTIC_RUINS, FLAG_BIG_LURE_MYSTIC_RUINS},
        {STAGE_ICECAP, FLAG_BIG_LURE_ICECAP},
        {STAGE_EGG_CARRIER_INSIDE, FLAG_BIG_LURE_EGG_CARRIER}};
    int i;

    for (i = 0; i < 6; i++) {
        setup(LEVEL_ITEM_LURE, CHARACTER_BIG, fields[i][0]);
        steps(1);
        CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
        CHECK_INT(big_lure_count, 1);
        CHECK_INT(extra.item->kind, LEVEL_ITEM_LURE + 1);
        setup(LEVEL_ITEM_LURE, CHARACTER_BIG, fields[i][0]);
        flags[fields[i][1]] = TRUE;
        steps(1);
        CHECK_INT(work.mode, LEVEL_ITEM_KILL);
        CHECK_INT(big_lure_count, 0);
    }
    setup(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_ICECAP);
    flags[FLAG_BIG_LURE_MYSTIC_RUINS] = TRUE;
    steps(1);
    CHECK_INT(big_lure_count, 2);
    setup(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_ICECAP);
    flags[FLAG_BIG_LURE_EGG_CARRIER] = TRUE; /* the game's bug: it's two */
    steps(1);
    CHECK_INT(big_lure_count, 3);
    setup(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_ICECAP);
    flags[FLAG_BIG_LURE_STATION_SQUARE] = TRUE; /* and this is none */
    steps(1);
    CHECK_INT(big_lure_count, 1);
}

/* with the mystic ruins', egg carrier's and icecap's lures taken, the count
 * picks the kind whose own flag is icecap's. so station square's stand ends
 * though its lure was never taken: the game's own bug */
TEST(station_squares_lure_is_lost_when_it_is_the_last)
{
    setup(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_STATION_SQUARE);
    flags[FLAG_BIG_LURE_MYSTIC_RUINS] = TRUE;
    flags[FLAG_BIG_LURE_EGG_CARRIER] = TRUE;
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    setup(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_STATION_SQUARE);
    flags[FLAG_BIG_LURE_MYSTIC_RUINS] = TRUE;
    flags[FLAG_BIG_LURE_EGG_CARRIER] = TRUE;
    flags[FLAG_BIG_LURE_ICECAP] = TRUE;
    steps(1);
    CHECK_INT(extra.item->kind, LEVEL_ITEM_COUNT - 1);
    CHECK_INT(work.mode, LEVEL_ITEM_KILL);
}

static void touch(int kind)
{
    record.flags = COLLISION_HIT;
    record.hit = &hit;
    hit.kind = (Uint16)kind;
}

TEST(a_stand_waits_for_a_touch)
{
    setup(LEVEL_ITEM_LIGHT_SHOES, CHARACTER_SONIC, STAGE_STATION_SQUARE);
    steps(2);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    CHECK_INT(registers, 1);
    CHECK_INT(extra.item->ang.y, NJM_DEG_ANG(3));
    CHECK_FLOAT(extra.item->pos.y, 30.0F);
    touch(COLLISION_ENEMY);
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    touch(COLLISION_PLAYER);
    record.flags = 0;
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    CHECK_INT(sounds, 0);
    touch(COLLISION_PLAYER);
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_TAKEN);
    CHECK_INT(sounds, 1);
}

/* player 0 looks at an item within 40, until it is taken */
TEST(a_player_near_looks)
{
    setup(LEVEL_ITEM_LIGHT_SHOES, CHARACTER_SONIC, STAGE_STATION_SQUARE);
    player.pos.x = 100.0F + 24.0F;
    player.pos.y = 30.0F;
    player.pos.z = 10.0F + 32.0F;
    steps(2); /* 40 off: too far */
    CHECK_INT(look_sets, 0);
    CHECK_INT(look_clears, 0);
    player.pos.z = 10.0F - 31.0F;
    steps(3);
    CHECK_INT(look_sets, 1);
    player.pos.y = 60.0F;
    steps(2);
    CHECK_INT(look_clears, 1);
    CHECK_INT(extra.item->flags, ITEM_SHOWN);
    player.pos.y = 30.0F;
    steps(1);
    CHECK_INT(look_sets, 2);
    CHECK_INT(extra.item->flags, ITEM_SHOWN | ITEM_WATCHED);
    touch(COLLISION_PLAYER);
    steps(1);
    CHECK_INT(look_clears, 2);
    CHECK_INT(extra.item->flags, ITEM_SHOWN);
}

static void setup_taken(int kind, int who, int where)
{
    setup(kind, who, where);
    player.pos.x = 9999.0F;
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    touch(COLLISION_PLAYER);
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_TAKEN);
}

TEST(an_upgrade_is_taken)
{
    static const struct {
        int who, where, event;
    } upgrades[LEVEL_ITEM_LURE] = {
        {CHARACTER_SONIC, STAGE_STATION_SQUARE, 357},
        {CHARACTER_SONIC, STAGE_STATION_SQUARE, 358},
        {CHARACTER_SONIC, STAGE_MYSTIC_RUINS, 359},
        {CHARACTER_TAILS, STAGE_STATION_SQUARE, 360},
        {CHARACTER_TAILS, STAGE_MYSTIC_RUINS, 361},
        {CHARACTER_KNUCKLES, STAGE_MYSTIC_RUINS, 362},
        {CHARACTER_KNUCKLES, STAGE_MYSTIC_RUINS, 363},
        {CHARACTER_AMY, STAGE_EGG_CARRIER, 364},
        {CHARACTER_AMY, STAGE_MYSTIC_RUINS, 365},
        {CHARACTER_E102, STAGE_EGG_CARRIER, 366},
        {CHARACTER_E102, STAGE_EGG_CARRIER, 367},
        {CHARACTER_BIG, STAGE_MYSTIC_RUINS, 368},
        {CHARACTER_BIG, STAGE_MYSTIC_RUINS, 369}};
    int i;

    for (i = 0; i < LEVEL_ITEM_LURE; i++) {
        setup_taken(i, upgrades[i].who, upgrades[i].where);
        sonic.upgrades = 0x2000;
        steps(1);
        CHECK_INT(runs, 0);
        CHECK_NEAR(extra.item->wave_frames[1], 10.25F, 0.001F);
        CHECK_NEAR(extra.item->wave_frames[2], 20.25F, 0.001F);
        check_point(&extra.item->pos, 100.0F, 20.0F, 10.0F);
        steps(89);
        CHECK_INT(runs, 89);
        CHECK_INT(starts, 0);
        CHECK_INT(sonic.upgrades, 0x2000);
        CHECK_INT(extra.item->flags, ITEM_SHOWN);
        steps(1);
        CHECK_INT(sonic.upgrades, 0x2000 | (1 << i));
        CHECK_INT(ends, 1);
        CHECK_INT(starts, 1);
        CHECK_INT(loaded, upgrades[i].event);
        CHECK_INT(flags[level_item_flags[i]], TRUE);
        CHECK_INT(extra.item->flags, 0);
#ifdef SA_US
        CHECK_INT(saves, 1);
#endif
        steps(89);
        CHECK_INT(work.mode, LEVEL_ITEM_TAKEN);
        CHECK_INT(runs, 89);
        steps(1);
        /* the hint's count started with the take, and ends the same step */
        CHECK_INT(work.mode, LEVEL_ITEM_KILL);
        CHECK_INT(pages_shown, 0);
        steps(1);
        CHECK_INT(kills, 1);
    }
}

TEST(a_lure_is_taken)
{
    static const int fields[][2] = {
        {STAGE_STATION_SQUARE, FLAG_BIG_LURE_STATION_SQUARE},
        {STAGE_STATION_SQUARE_2, FLAG_BIG_LURE_STATION_SQUARE},
        {STAGE_STATION_SQUARE_3, FLAG_BIG_LURE_STATION_SQUARE},
        {STAGE_MYSTIC_RUINS, FLAG_BIG_LURE_MYSTIC_RUINS},
        {STAGE_ICECAP, FLAG_BIG_LURE_ICECAP},
        {STAGE_EGG_CARRIER_INSIDE, FLAG_BIG_LURE_EGG_CARRIER}};
    int i;

    for (i = 0; i < 6; i++) {
        setup_taken(LEVEL_ITEM_LURE, CHARACTER_BIG, fields[i][0]);
        steps(90);
        CHECK_INT(flags[fields[i][1]], FALSE);
        CHECK_INT(pages_shown, 0);
        steps(1);
        CHECK_INT(flags[fields[i][1]], TRUE);
        CHECK_INT(big_lure_count, 2);
        CHECK_INT(starts, 0);
        CHECK_INT(runs, 0);
        CHECK_INT(sonic.upgrades, 0);
        CHECK_INT(extra.item->flags, 0);
        CHECK_INT(pages_shown, 1);
#ifdef SA_US
        CHECK_PTR(pages_given, level_item_lure_pages[0]);
#else
        CHECK_PTR(pages_given, level_item_lure_pages[1]);
#endif
        steps(90);
        CHECK_INT(work.mode, LEVEL_ITEM_KILL);
    }
    /* four is the most */
    setup_taken(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_ICECAP);
    big_lure_count = 4;
    steps(91);
    CHECK_INT(big_lure_count, 4);
}

/* the first of the lures counts as one: its hint, its floor's blue and its
 * waves' textures */
TEST(the_first_lure_is_a_lure)
{
    setup_taken(LEVEL_ITEM_LURE, CHARACTER_BIG, STAGE_ICECAP);
    extra.item->kind = LEVEL_ITEM_LURE;
    time_now = 27;
    steps(91);
    CHECK_INT(pages_shown, 1);
    CHECK_PTR(pages_given, level_item_lure_pages[0]);
    CHECK_INT(wave_material.attr_texId, level_item_wave_textures[1][1]);
    extra.item->time = TAKE_STEPS;
    draws = 0;
    task.draw(&task);
    CHECK_FLOAT(drawn[3].blue, 1.0F);
    CHECK_FLOAT(drawn[3].green, 0.0F);
}

/* the light and the waves show a texture for two steps of the clock */
TEST(the_textures_go_by_the_clock)
{
    int i;

    for (i = 0; i < 40; i++) {
        setup(LEVEL_ITEM_LIGHT_SHOES, CHARACTER_SONIC, STAGE_STATION_SQUARE);
        player.pos.x = 9999.0F;
        steps(1);
        time_now = i;
        steps(1);
        CHECK_INT(light_material.attr_texId,
                  level_item_light_textures[i / 2 % 8]);
        work.mode = LEVEL_ITEM_TAKEN;
        steps(1);
        CHECK_INT(wave_material.attr_texId,
                  level_item_wave_textures[0][i / 2 % 4]);
        extra.item->kind = LEVEL_ITEM_LURE + 1;
        steps(1);
        CHECK_INT(wave_material.attr_texId,
                  level_item_wave_textures[1][i / 2 % 4]);
    }
}

TEST(a_stand_that_only_hints)
{
    setup(LEVEL_ITEM_LIGHT_SHOES, CHARACTER_SONIC, STAGE_STATION_SQUARE);
    steps(1);
    work.mode = LEVEL_ITEM_HINT;
    extra.item->flags = ITEM_STEP_CHILDREN;
    steps(91);
    CHECK_INT(extra.item->hint_mode, HINT_SHOWN);
    CHECK_INT(child_steps, 91);
    steps(89);
    CHECK_INT(work.mode, LEVEL_ITEM_HINT);
    steps(1);
    CHECK_INT(work.mode, LEVEL_ITEM_KILL);
    CHECK_INT(extra.item->flags, 0);
    CHECK_INT(draws, 0);
    work.mode = LEVEL_ITEM_STILL;
    steps(5);
    CHECK_INT(kills, 0);
    CHECK_INT(work.mode, LEVEL_ITEM_STILL);
}

TEST(the_waves_play_and_fade)
{
    int i;

    setup_taken(LEVEL_ITEM_LIGHT_SHOES, CHARACTER_SONIC, STAGE_STATION_SQUARE);
    steps(1);
    for (i = 0; i < 160; i++) {
        Float frame = extra.item->wave_frames[0];
        Float fade = extra.item->wave_fades[0];

        CHECK(frame >= 0.0F && frame < 30.0F);
        if (frame < 6.0F) {
            CHECK_NEAR(fade, (frame / 6.0F) - 1.0F, 0.001F);
        } else if (frame > 24.0F) {
            CHECK_NEAR(fade, ((30.0F - frame) / 6.0F) - 1.0F, 0.001F);
        } else {
            CHECK_FLOAT(fade, 0.0F);
        }
        steps(1);
        CHECK_FLOAT(extra.item->wave_frames[0],
                    frame + 0.25F >= 30.0F ? 0.0F : frame + 0.25F);
    }
}

/* the glint: one step in ten, up to 3 off the item each way */
TEST(an_item_glints)
{
    Float unit = 1.0F / RAND_SCALE;

    setup(LEVEL_ITEM_LIGHT_SHOES, CHARACTER_SONIC, STAGE_STATION_SQUARE);
    steps(1);
    random_count = 1;
    randoms[0] = (int)(0.101F * unit);
    steps(1);
    CHECK_INT(glints, 0);
    random_count = 6;
    random_next = 0;
    randoms[0] = (int)(0.099F * unit);
    randoms[1] = (int)(0.25F * unit);
    randoms[2] = (int)(0.5F * unit);
    randoms[3] = (int)(0.75F * unit);
    randoms[4] = (int)(0.5F * unit);
    randoms[5] = (int)(0.2F * unit);
    steps(1);
    CHECK_INT(glints, 1);
    check_point(&glint_at, 98.5F, 30.0F, 11.5F);
    CHECK_NEAR(glint_rate, 0.5F, 0.001F);
    CHECK_NEAR(glint_size, 0.15F, 0.001F);
}

TEST(the_sparks)
{
    Float unit = 1.0F / RAND_SCALE;
    int i;

    setup(LEVEL_ITEM_ANCIENT_LIGHT, CHARACTER_SONIC, STAGE_MYSTIC_RUINS);
    random_count = 6;
    random_next = 0;
    randoms[0] = (int)(0.5F * unit); /* 4 degrees */
    randoms[1] = (int)(0.4F * unit);
    randoms[2] = (int)(0.2F * unit); /* a frame each 2 steps */
    randoms[3] = 0; /* 3 degrees */
    randoms[4] = (int)(0.6F * unit); /* the other way */
    randoms[5] = 0; /* a frame each step */
    steps(1);
    for (i = 0; i < SPARKS; i++) {
        struct level_item_spark *spark = &extra.item->sparks[i];

        CHECK_NEAR((Float)spark->ang.x, (Float)(i * 0x2000), 1.0F);
        CHECK_INT(spark->spin.x, 0);
        CHECK_NEAR((Float)spark->spin.y, i & 1 ? -546.0F : 728.0F, 1.0F);
        CHECK_NEAR(spark->rate, i & 1 ? 1.0F : 0.5F, 0.001F);
    }
    /* just a half doesn't turn one round */
    random_count = 6;
    random_next = 0;
    randoms[1] = (int)(0.5F * unit);
    level_item_init_sparks();
    CHECK_NEAR((Float)extra.item->sparks[0].spin.y, 728.0F, 1.0F);
    extra.item->sparks[2].spin.x = 7;
    random_count = 0;
    steps(3);
    CHECK_NEAR((Float)extra.item->sparks[1].ang.y, -546.0F * 3.0F, 3.0F);
    CHECK_NEAR(extra.item->sparks[1].frame, 3.0F, 0.001F);
    CHECK_NEAR(extra.item->sparks[0].frame, 1.5F, 0.001F);
    CHECK_NEAR((Float)extra.item->sparks[2].ang.x, 16384.0F + 21.0F, 1.0F);
}

TEST(the_ancient_light_draws_its_glow_and_sparks)
{
    setup(LEVEL_ITEM_ANCIENT_LIGHT, CHARACTER_SONIC, STAGE_MYSTIC_RUINS);
    steps(1);
    draws = 0;
    time_now = 13;
    extra.item->sparks[1].ang.x = 0;
    extra.item->sparks[1].ang.y = 0x4000;
    extra.item->sparks[1].frame = 10.5F;
    task.draw(&task);
    CHECK_INT(draws, 2 + 5);
    CHECK_PTR(drawn[0].what, level_item_light_object);
    CHECK_PTR(drawn[1].what, &level_item_floor_object);
    CHECK_PTR(drawn[2].what, &level_item_glow_sprite);
    check_point(&drawn[2].at, 100.0F, 20.0F, 10.0F);
    CHECK_FLOAT(drawn[2].frame, 5.0F);
    CHECK_PTR(drawn[3].what, &level_item_spark_sprite);
    check_point(&drawn[3].at, 100.0F, 20.0F, 18.0F);
    check_point(&drawn[4].at, 108.0F, 20.0F, 10.0F);
    CHECK_FLOAT(drawn[4].frame, 2.0F);
    check_point(&drawn[5].at, 100.0F, 12.0F, 10.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_stand_draws_with_its_item)
{
    setup(LEVEL_ITEM_JET_ANKLET, CHARACTER_TAILS, STAGE_STATION_SQUARE);
    steps(2);
    draws = 0;
    work.ang.y = 0x4000;
    extra.item->ang.y = 0x8000;
    presents = 0;
    task.draw(&task);
    CHECK_INT(presents, 1);
    CHECK_INT(draws, 3);
    check_point(&drawn[0].at, 100.0F, 20.0F, 10.0F);
    check_point(&drawn[0].z, 1.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[0].texlist, NULL);
    CHECK_PTR(drawn[2].what, &level_item_jet_anklet_object);
    CHECK_PTR(drawn[2].texlist, &tails_texlist);
    check_point(&drawn[2].at, 100.0F, 30.0F, 10.0F);
    check_point(&drawn[2].z, 0.0F, 0.0F, -1.0F);
    in_view = FALSE;
    task.draw(&task);
    CHECK_INT(draws, 3);
    in_view = TRUE;
    extra.item->flags = 0;
    task.draw(&task);
    CHECK_INT(draws, 5);
    extra.item->flags = ITEM_SHOWN;
    extra.item->kind = LEVEL_ITEM_COUNT; /* the lure past the last */
    task.draw(&task);
    CHECK_INT(draws, 7);
    CHECK_INT(_stack_size_, DEPTH);
    /* one without its record yet */
    task.destructor(&task);
    in_view = FALSE;
    presents = 0;
    task.draw(&task);
    CHECK_INT(presents, 0);
}

/* the waves and the floor over the take, with fade the share the time
 * gives */
TEST(a_taken_item_draws_in_its_waves)
{
    int kind;

    for (kind = 0; kind < 2; kind++) {
        setup(kind == 0 ? LEVEL_ITEM_JET_ANKLET : LEVEL_ITEM_LURE,
              kind == 0 ? CHARACTER_TAILS : CHARACTER_BIG,
              STAGE_STATION_SQUARE);
        steps(1);
        work.mode = LEVEL_ITEM_TAKEN;
        work.ang.y = 0x4000;
        extra.item->time = 45;
        extra.item->wave_fades[0] = 0.0F;
        extra.item->wave_fades[1] = -0.5F;
        extra.item->wave_frames[1] = 7.0F;
        draws = 0;
        task.draw(&task);
        CHECK_INT(draws, 5);
        CHECK_PTR(drawn[0].what, level_item_wave_action);
        CHECK_NEAR(drawn[0].alpha, -0.5F, 0.001F);
        check_point(&drawn[0].at, 100.0F, 20.0F, 10.0F);
        check_point(&drawn[0].z, 1.0F, 0.0F, 0.0F);
        CHECK_NEAR(drawn[1].alpha, -0.75F, 0.001F);
        CHECK_FLOAT(drawn[1].frame, 7.0F);
        CHECK_NEAR(drawn[2].alpha, -1.0F, 0.001F);
        CHECK_PTR(drawn[3].what, &level_item_floor_object);
        CHECK_FLOAT(drawn[3].alpha, 0.0F);
        CHECK_FLOAT(drawn[3].green, 0.0F);
        CHECK_FLOAT(alpha_now, 0.0F);
        extra.item->time = 75;
        draws = 0;
        task.draw(&task);
        CHECK_NEAR(drawn[0].alpha, (75.0F / 90.0F) - 1.0F, 0.001F);
        CHECK_FLOAT(drawn[3].alpha, 0.0F);
        extra.item->time = 135; /* the floor fades with them now */
        draws = 0;
        task.draw(&task);
        CHECK_NEAR(drawn[0].alpha, -0.5F, 0.001F);
        CHECK_NEAR(drawn[3].alpha, -0.5F, 0.001F);
        extra.item->time = 180;
        draws = 0;
        task.draw(&task);
        CHECK_FLOAT(drawn[3].alpha, -1.0F);
        CHECK_FLOAT(drawn[3].green, kind == 0 ? 1.0F : 0.0F);
        CHECK_FLOAT(drawn[3].blue, kind == 0 ? 0.0F : 1.0F);
        CHECK_INT(_stack_size_, DEPTH);
    }
}

TEST(the_set_editor_shows_the_item)
{
    setup(LEVEL_ITEM_JET_ANKLET, CHARACTER_TAILS, STAGE_STATION_SQUARE);
    editing = TRUE;
    steps(1);
    CHECK_INT(blocks, 1);
    CHECK_INT(work.mode, LEVEL_ITEM_WAIT);
    CHECK_PTR(work.collision, NULL);
    CHECK_INT(draws, 3);
    CHECK_INT(note_count, 2);
    CHECK_INT(notes[0].at, NJM_LOCATION(17, 19));
    CHECK_STR(notes[0].text, "-> ITEM NUMBER");
    CHECK_INT(notes[1].at, NJM_LOCATION(20, 20));
    CHECK_STR(notes[1].text, level_item_names[LEVEL_ITEM_JET_ANKLET]);
    work.scl.x = (Float)LEVEL_ITEM_RHYTHM_BROOCH; /* not found here */
    work.ang.y = 9;
    steps(1);
    CHECK_INT(blocks, 1);
    CHECK_INT(extra.item->kind, LEVEL_ITEM_JET_ANKLET);
    CHECK_INT(extra.item->ang.y, 9);
    CHECK_INT(extra.item->flags, ITEM_SHOWN);
    task.destructor(&task);
    CHECK_INT(blocks, 0);
}

struct task *task_create(Uint16 create, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(create, TASK_MOTION | TASK_WORK | TASK_FORCE | TASK_EXTRA);
    CHECK_INT(level, 3);
    CHECK_PTR(step, level_item_step);
    return &task;
}

TEST(a_stand_is_made)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    setup(0, CHARACTER_BIG, STAGE_ICECAP);
    level_item_create(LEVEL_ITEM_LURE, &pos);
    CHECK_FLOAT(work.scl.x, 13.0F);
    check_point(&work.pos, 1.0F, 2.0F, 3.0F);
}
