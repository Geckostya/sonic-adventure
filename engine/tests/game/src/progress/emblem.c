/* the emblems, src/progress/emblem.c: their bits in the save, the count,
 * the stories' and missions' numbers in each grade and their overlaps, the
 * fields' pickups from placement to taking, the editor's view of one, the
 * shine of a taken emblem and its blinking count, and the count display
 * (its blink, its fade and the US release's changes) */
#include "check.h"

#include <math.h>
#include <string.h>

#include "fakes/xmtrx.h"
#include "progress/emblem.c"

/* ---- the fakes --------------------------------------------------------------- */

static NJS_MATRIX stack_room[8];

static struct task tasks[4];
static struct task_work works[4];
static int task_count;
static Uint16 created_flags;
static int created_level;
static void (*created_step)(struct task *task);
static Bool pool_empty;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    created_flags = flags;
    created_level = level;
    created_step = step;
    if (pool_empty) {
        return NULL;
    }
    task = &tasks[task_count];
    memset(task, 0, sizeof *task);
    memset(&works[task_count], 0, sizeof works[0]);
    task->work = &works[task_count++];
    task->step = step;
    return task;
}

static struct task *killed;
static int kills;

void task_kill(struct task *task)
{
    killed = task;
    kills++;
}

static struct task *placement_killed;

void placement_kill(struct task *task)
{
    placement_killed = task;
}

static Bool leaving;

Bool placement_try_leave(struct task *task)
{
    (void)task;
    return leaving;
}

static Bool editing;

Bool placement_editing(struct task *task)
{
    (void)task;
    return editing;
}

static int writes;

int save_update_write(void)
{
    writes++;
    return 0;
}

static Uint16 stage_act_now;

Uint16 stage_get_stage_act(void)
{
    return stage_act_now;
}

static struct collision_work collision;
static const struct collision_shape *collision_shapes;
static int collision_kind;
static int collision_count;
static int registers;

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    (void)unused;
    memset(&collision, 0, sizeof collision);
    collision.owner = task;
    task->work->collision = &collision;
    collision_shapes = shapes;
    collision_kind = kind;
    collision_count = count;
}

void collision_register(struct task_work *work)
{
    CHECK_PTR(work->collision, &collision);
    registers++;
}

static int vibrations;
static int vibration_args[4];

void vibration_start(int pad, int power, int freq, int time)
{
    vibration_args[0] = pad;
    vibration_args[1] = power;
    vibration_args[2] = freq;
    vibration_args[3] = time;
    vibrations++;
}

static int sounds;

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_NOTICE);
    CHECK_INT(id + priority + volume, 0);
    sounds++;
    return 0;
}

/* the numbers drawn: each value and color */
static Uint32 number_values[256];
static Uint32 number_colors[256];
static Float number_x[256];
static int number_count;

void hud_draw_number(struct hud_number *number)
{
    number_values[number_count & 255] = number->value;
    number_colors[number_count & 255] = number->color;
    number_x[number_count++ & 255] = number->pos.x;
}

static NJS_OBJECT *trees[8];
static Float tree_x[8];
static Float tree_scale[8];
static int tree_count;

void draw_tree(NJS_OBJECT *object)
{
    trees[tree_count & 7] = object;
    tree_x[tree_count & 7] = host_xmtrx[12];
    tree_scale[tree_count++ & 7] = host_xmtrx[5];
}

static Float material_alpha = 99.0F;

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 0.0F);
    material_alpha = alpha;
}

static NJS_TEXLIST *texture_set;

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture_set = texlist;
    return 1;
}

struct printed {
    Int loc;
    char text[16];
};
static struct printed prints[16];
static int print_count;

void njPrintC(Int loc, const char *s)
{
    prints[print_count & 15].loc = loc;
    strncpy(prints[print_count++ & 15].text, s, 15);
}

static NJS_TEXLIST *loaded;
static NJS_TEXLIST *released;
/* the calls the display's start makes in order */
static char start_calls[64];
static int start_call_count;

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    loaded = texlist;
    start_calls[start_call_count++ & 31] = 'l';
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released = texlist;
    return 1;
}

void stream_destroy(void)
{
    start_calls[start_call_count++ & 31] = 'd';
}

void stream_reset(void)
{
    start_calls[start_call_count++ & 31] = 'r';
}

static int draws_2d;
static Uint32 quad_color;
static Float quad_pri;

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 4);
    CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT);
    CHECK_FLOAT(p->p[2].x, SCREEN_WIDTH);
    CHECK_FLOAT(p->p[2].y, SCREEN_HEIGHT);
    quad_color = p->col[3].color;
    quad_pri = pri;
    draws_2d++;
}

static int sprites;
static Float sprite_alpha;
static NJS_ARGB constant;

void njSetConstantMaterial(NJS_ARGB *color)
{
    constant = *color;
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, sprites % 2);
    CHECK_FLOAT(pri, 0.0F);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_PTR(sp->tlist, &show_count_texlist);
    CHECK_FLOAT(sp->p.x, SCREEN_MIDDLE_X);
    CHECK_FLOAT(sp->p.y, 256.0F);
    sprite_alpha = constant.a;
    sprites++;
}

#ifdef SA_US
static Bool in_control;

Bool event_in_control(void)
{
    return in_control;
}
#endif

static struct task_work camera;

static void world_init(void)
{
    njInitMatrix(stack_room, 8, 0);
    camera_work = &camera;
}

/* ---- the bits ------------------------------------------------------------- */

static struct save save;

TEST(set_check_count_and_clear)
{
    int n;

    memset(&save, 0, sizeof save);
    for (n = 0; n < EMBLEM_BYTES * 8; n++) {
        CHECK_INT(emblem_check(&save, n), FALSE);
    }
    CHECK_INT(emblem_count(&save), 0);
    for (n = 0; n < EMBLEM_BYTES * 8; n += 3) {
        emblem_set(&save, n);
    }
    for (n = 0; n < EMBLEM_BYTES * 8; n++) {
        CHECK_INT(emblem_check(&save, n), n % 3 == 0);
    }
    CHECK_INT(emblem_count(&save), (EMBLEM_BYTES * 8 + 2) / 3);
    emblem_clear_all(&save);
    CHECK_INT(emblem_count(&save), 0);
    for (n = 0; n < EMBLEM_BYTES; n++) {
        CHECK_INT(save.emblems[n], 0);
    }
}

TEST(each_bit_alone)
{
    int n;

    for (n = 0; n < EMBLEM_BYTES * 8; n++) {
        memset(&save, 0, sizeof save);
        emblem_set(&save, n);
        CHECK_INT(save.emblems[n / 8], (Sint8)(1 << (n % 8)));
        CHECK_INT(emblem_count(&save), 1);
        CHECK_INT(emblem_check(&save, n), TRUE);
        CHECK_INT(emblem_check(&save, n ^ 1), FALSE);
    }
}

TEST(count_of_full_bytes)
{
    memset(&save, 0xff, sizeof save);
    CHECK_INT(emblem_count(&save), EMBLEM_BYTES * 8);
    /* clear touches only the emblems */
    emblem_clear_all(&save);
    CHECK_INT(emblem_count(&save), 0);
    CHECK_INT(((Uint8 *)&save)[sizeof save - 1], 0xff);
}

TEST(setting_writes_the_save_in_a_field)
{
    static const int modes[] = {GAME_MODE_FIELD, GAME_MODE_ACTION,
                                GAME_MODE_LOGO};
    int i;

    for (i = 0; i < 3; i++) {
        game_mode = modes[i];
        writes = 0;
        emblem_set_story(&save, CHARACTER_SONIC);
        CHECK_INT(writes, modes[i] == GAME_MODE_FIELD);
    }
}

/* ---- the numbers --------------------------------------------------------------- */

TEST(story_numbers)
{
    static const struct {
        int character;
        int number;
    } stories[] = {
        {CHARACTER_SONIC, 111}, {CHARACTER_TAILS, 112},
        {CHARACTER_KNUCKLES, 113}, {CHARACTER_AMY, 114},
        {CHARACTER_E102, 115},  {CHARACTER_BIG, 116},
        /* Eggman and Tikal fall on the next character's */
        {CHARACTER_EGGMAN, 112}, {CHARACTER_TIKAL, 114},
    };
    int i;

    for (i = 0; i < 8; i++) {
        memset(&save, 0, sizeof save);
        emblem_set_story(&save, stories[i].character);
        CHECK_INT(emblem_check(&save, stories[i].number), TRUE);
        CHECK_INT(emblem_count(&save), 1);
        CHECK_INT(emblem_check_story(&save, stories[i].character), TRUE);
    }
}

/* the reference: count the stages marked up to this one */
static int model_number(int character, int stage, int mission)
{
    static const Uint16 marks[8] = {0x07fe, 0, 0x0354, 0x02f0,
                                    0,      0x1408, 0x1426, 0x110a};
    int number = -1;
    int c;
    int s;

    for (c = 0; c <= character; c++) {
        for (s = 0; s < 16; s++) {
            if ((marks[c] >> s) & 1 && (c < character || s <= stage)) {
                number++;
            }
        }
    }
    return number + mission * 32;
}

TEST(mission_numbers_of_the_action_stages_property)
{
    int character;
    int stage;
    int mission;

    for (character = 0; character < CHARACTER_COUNT; character++) {
        for (stage = 1; stage <= STAGE_ACTION_LAST; stage++) {
            for (mission = 0; mission < 3; mission++) {
                CHECK_INT(emblem_mission_number(character, stage, mission),
                          model_number(character, stage, mission));
            }
        }
    }
}

TEST(each_characters_stages_take_a_number_of_their_own)
{
    static const struct {
        int character;
        int stage;
        int number;
    } firsts[] = {
        {CHARACTER_SONIC, STAGE_BEACH, 0},
        {CHARACTER_SONIC, STAGE_FINAL, 9},
        {CHARACTER_TAILS, STAGE_WINDY, 10},
        {CHARACTER_TAILS, STAGE_CASINO, 14},
        {CHARACTER_KNUCKLES, STAGE_HIGHWAY, 15},
        {CHARACTER_KNUCKLES, STAGE_CASINO, 19},
        {CHARACTER_AMY, STAGE_TWINKLE, 20},
        {CHARACTER_AMY, STAGE_SHELTER, 22},
        {CHARACTER_E102, STAGE_BEACH, 23},
        {CHARACTER_E102, STAGE_SHELTER, 27},
        {CHARACTER_BIG, STAGE_BEACH, 28},
        {CHARACTER_BIG, STAGE_SHELTER, 31},
    };
    Uint32 taken = 0;
    int i;
    int character;

    for (i = 0; i < 12; i++) {
        CHECK_INT(emblem_mission_number(firsts[i].character, firsts[i].stage, 0),
                  firsts[i].number);
        CHECK_INT(emblem_mission_number(firsts[i].character, firsts[i].stage, 2),
                  firsts[i].number + 64);
    }
    /* the 32 marked stages fill a block once each */
    for (character = 0; character < CHARACTER_COUNT; character++) {
        int stage;

        for (stage = 1; stage <= STAGE_ACTION_LAST; stage++) {
            if ((emblem_stages[character] >> stage) & 1) {
                int n = emblem_mission_number(character, stage, 0);

                CHECK((taken >> n & 1) == 0);
                taken |= 1U << n;
            }
        }
    }
    CHECK_INT(taken, 0xffffffffU);
}

TEST(a_stage_not_marked_falls_on_the_one_before)
{
    /* Tails has no Beach: his number before his first, Sonic's last */
    CHECK_INT(emblem_mission_number(CHARACTER_TAILS, STAGE_BEACH, 0), 9);
    CHECK_INT(emblem_mission_number(CHARACTER_SONIC, STAGE_SHELTER, 0), 9);
    /* Eggman marks nothing: Sonic's last */
    CHECK_INT(emblem_mission_number(CHARACTER_EGGMAN, STAGE_WINDY, 1), 9 + 32);
    /* and the first character's below its first stage is -1 */
    CHECK_INT(emblem_mission_number(CHARACTER_SONIC, 0 + 1, 0) - 1, -1);
}

TEST(mission_numbers_of_the_mini_games_and_the_race)
{
    static const struct {
        int stage;
        int mission;
        int number;
    } numbers[] = {
        {STAGE_PRACTICE, 0, 100}, {STAGE_PRACTICE, 1, 105},
        {STAGE_PRACTICE, 2, 110}, {STAGE_CART, 0, 96},
        {STAGE_SHOOTING1, 0, 97}, {STAGE_SHOOTING2, 0, 98},
        {STAGE_SUNABOARD, 0, 99}, {STAGE_CART, 1, 101},
        {STAGE_SUNABOARD, 2, 109}, {STAGE_ALIFE_RACE, 0, 106},
        {STAGE_ALIFE_RACE, 1, 107}, {STAGE_ALIFE_RACE, 2, 108},
    };
    int i;
    int character;

    for (character = 0; character < CHARACTER_COUNT; character++) {
        for (i = 0; i < 12; i++) {
            CHECK_INT(emblem_mission_number(character, numbers[i].stage,
                                            numbers[i].mission),
                      numbers[i].number);
        }
    }
    /* the race's share grade C's cart's and Sky Chases' */
    CHECK_INT(emblem_mission_number(0, STAGE_CART, 2),
              emblem_mission_number(0, STAGE_ALIFE_RACE, 0));
    CHECK_INT(emblem_mission_number(0, STAGE_SHOOTING2, 2),
              emblem_mission_number(0, STAGE_ALIFE_RACE, 2));
}

TEST(other_stages_number_0)
{
    static const int others[] = {STAGE_CHAOS0,         STAGE_E101_R,
                                 STAGE_STATION_SQUARE, STAGE_PAST,
                                 STAGE_ALIFE_SS,       STAGE_ALIFE_MR,
                                 STAGE_COUNT,          100};
    int i;

    for (i = 0; i < 8; i++) {
        CHECK_INT(emblem_mission_number(CHARACTER_SONIC, others[i], 2), 0);
    }
    /* a stage below 0 is an action stage none marks: the number before
     * the character's first */
    CHECK_INT(emblem_mission_number(CHARACTER_SONIC, -1, 2), 63);
    CHECK_INT(emblem_mission_number(CHARACTER_TAILS, -1, 0), 9);
}

TEST(set_and_check_missions)
{
    memset(&save, 0, sizeof save);
    game_mode = GAME_MODE_ACTION;
    emblem_set_mission(&save, CHARACTER_KNUCKLES, STAGE_RUIN, 1);
    CHECK_INT(emblem_check(&save, 18 + 32), TRUE);
    CHECK_INT(emblem_check_mission(&save, CHARACTER_KNUCKLES, STAGE_RUIN, 1),
              TRUE);
    CHECK_INT(emblem_check_mission(&save, CHARACTER_KNUCKLES, STAGE_RUIN, 0),
              FALSE);
    CHECK_INT(emblem_count(&save), 1);
}

/* ---- the fields' pickups ---------------------------------------------------- */

static struct task pickup;
static struct task_work pickup_work;

static void pickup_start(int stage, Float id)
{
    memset(&pickup, 0, sizeof pickup);
    memset(&pickup_work, 0, sizeof pickup_work);
    pickup.work = &pickup_work;
    pickup.step = emblem_step;
    pickup_work.scl.x = id;
    stage_act_now = (Uint16)STAGE_ACT(stage, 1);
    world_init();
    emblem_step(&pickup);
}

TEST(each_fields_four_pickups)
{
    static const struct {
        int stage;
        int first;
    } fields[] = {
        {STAGE_STATION_SQUARE, 118},   {STAGE_STATION_SQUARE_2, 118},
        {STAGE_STATION_SQUARE_3, 118}, {STAGE_EGG_CARRIER, 122},
        {STAGE_EGG_CARRIER_2, 122},    {STAGE_EGG_CARRIER_3, 122},
        {STAGE_MYSTIC_RUINS, 126},     {STAGE_PAST, 126},
        {STAGE_EGG_CARRIER_INSIDE, 118}, {STAGE_BEACH, 118},
        {STAGE_ALIFE_RACE, 118},
    };
    static const struct {
        Float id;
        int add;
    } ids[] = {{0.0F, 0}, {0.99F, 0}, {1.0F, 1}, {1.99F, 1}, {2.0F, 2},
               {2.99F, 2}, {3.0F, 3}, {50.0F, 3}, {-1.0F, 0}};
    int f;
    int i;

    for (f = 0; f < 11; f++) {
        for (i = 0; i < 9; i++) {
            pickup_start(fields[f].stage, ids[i].id);
            CHECK_INT(VARS(&pickup_work)->number, fields[f].first + ids[i].add);
        }
    }
}

TEST(a_pickup_starts_waiting_with_its_shape)
{
    memset(saves, 0, sizeof saves[0]);
    save_slot = 0;
    pickup_start(STAGE_MYSTIC_RUINS, 2.0F);
    CHECK_INT(pickup_work.mode, EMBLEM_WAIT);
    CHECK_PTR(VARS(&pickup_work)->object, &emblem_object);
    CHECK(pickup.draw == emblem_draw);
    CHECK(pickup.destructor == emblem_destroy);
    CHECK_PTR(collision_shapes, &emblem_shape);
    CHECK_INT(collision_kind, COLLISION_PICKUP);
    CHECK_INT(collision_count, 1);
    CHECK_FLOAT(collision.radius, 5.0F);
    CHECK_INT(emblem_shape.flags & 0xf, SHAPE_SPHERE);
    CHECK_FLOAT(emblem_shape.radius, 5.0F);
    CHECK_INT(emblem_shape.push, PUSH_FIRM(PUSH_PLAYERS | PUSH_ENEMIES | PUSH_OTHERS));
    /* its destructor kills it */
    pickup.destructor(&pickup);
    CHECK_PTR(killed, &pickup);
}

TEST(a_pickup_taken_before_goes)
{
    save_slot = 1;
    memset(&saves[1], 0, sizeof saves[1]);
    emblem_set(&saves[1], 125);
    pickup_start(STAGE_EGG_CARRIER, 3.0F);
    CHECK_INT(pickup_work.mode, EMBLEM_TAKEN);
    emblem_step(&pickup);
    CHECK_PTR(placement_killed, &pickup);
}

TEST(a_pickup_turns_draws_and_registers_while_it_waits)
{
    memset(saves, 0, sizeof saves[0]);
    save_slot = 0;
    pickup_start(STAGE_STATION_SQUARE, 0.0F);
    pickup_work.ang.x = 0x100;
    pickup_work.pos.x = 7.0F;
    emblem_step(&pickup);
    emblem_step(&pickup);
    CHECK_INT(pickup_work.ang.y, 0x200);
    CHECK_INT(registers, 2);
    CHECK_INT(tree_count, 2);
    CHECK_PTR(trees[0], &emblem_object);
    CHECK_FLOAT(tree_x[0], 7.0F);
    CHECK_PTR(texture_set, &emblem_texlist);
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(pickup_work.mode, EMBLEM_WAIT);
}

#ifdef SA_US
#define LATER_STEP frame_step
#else
#define LATER_STEP frame_step
#endif

TEST(a_pickup_draws_only_on_a_frames_first_step)
{
    pickup_start(STAGE_STATION_SQUARE, 0.0F);
    frame_step = 1;
    emblem_step(&pickup);
    CHECK_INT(tree_count, 0);
    CHECK_INT(registers, 1);
    frame_step = 0;
    emblem_step(&pickup);
    CHECK_INT(tree_count, 1);
}

static struct task player_task;
static struct task_work toucher_work;
static struct collision_work player_collision;

static void touch(int kind, int player)
{
    memset(&player_task, 0, sizeof player_task);
    memset(&toucher_work, 0, sizeof toucher_work);
    player_task.work = &toucher_work;
    PLAYER_VARS(&toucher_work)->player = (Uint8)player;
    player_collision.kind = (Uint16)kind;
    player_collision.owner = &player_task;
    collision.flags |= COLLISION_HIT;
    collision.hit = &player_collision;
}

TEST(a_player_takes_the_pickup)
{
    memset(&saves[2], 0, sizeof saves[2]);
    save_slot = 2;
    game_mode = GAME_MODE_FIELD;
    pickup_start(STAGE_MYSTIC_RUINS, 1.0F);
    pickup_work.pos.x = 1.0F;
    pickup_work.pos.y = 2.0F;
    pickup_work.pos.z = 3.0F;
    touch(COLLISION_PLAYER, 1);
    emblem_step(&pickup);
    CHECK_INT(pickup_work.mode, EMBLEM_TAKEN);
    CHECK_INT(emblem_check(&saves[2], 127), TRUE);
    CHECK_INT(emblem_count(&saves[2]), 1);
    CHECK_INT(writes, 1);
    CHECK_INT(vibrations, 1);
    CHECK_INT(vibration_args[0], 1);
    CHECK_INT(vibration_args[1], 1);
    CHECK_INT(vibration_args[2], 48);
    CHECK_INT(vibration_args[3], 0);
    /* a shine where it was */
    CHECK_INT(task_count, 1);
    CHECK_INT(created_flags, TASK_WORK);
    CHECK_INT(created_level, 3);
    CHECK(created_step == shine_init);
    CHECK_FLOAT(WORK(&tasks[0])->pos.x, 1.0F);
    CHECK_FLOAT(WORK(&tasks[0])->pos.y, 2.0F);
    CHECK_FLOAT(WORK(&tasks[0])->pos.z, 3.0F);
    /* the step still draws and registers it */
    CHECK_INT(tree_count, 1);
    CHECK_INT(registers, 1);
}

TEST(a_touch_by_another_kind_or_none_takes_nothing)
{
    static const int kinds[] = {1, 2, COLLISION_PICKUP, 9};
    int i;

    memset(saves, 0, sizeof saves[0]);
    save_slot = 0;
    for (i = 0; i < 4; i++) {
        pickup_start(STAGE_STATION_SQUARE, 0.0F);
        touch(kinds[i], 0);
        emblem_step(&pickup);
        CHECK_INT(pickup_work.mode, EMBLEM_WAIT);
    }
    /* a hit left from before without the flag */
    pickup_start(STAGE_STATION_SQUARE, 0.0F);
    touch(COLLISION_PLAYER, 0);
    collision.flags = 0;
    emblem_step(&pickup);
    CHECK_INT(pickup_work.mode, EMBLEM_WAIT);
    CHECK_INT(emblem_count(&saves[0]), 0);
}

TEST(a_pickup_taken_without_a_shine)
{
    memset(saves, 0, sizeof saves[0]);
    save_slot = 0;
    pickup_start(STAGE_STATION_SQUARE, 0.0F);
    touch(COLLISION_PLAYER, 0);
    pool_empty = TRUE;
    emblem_step(&pickup);
    CHECK_INT(pickup_work.mode, EMBLEM_TAKEN);
    CHECK_INT(emblem_check(&saves[0], 118), TRUE);
}

TEST(a_pickup_leaving_does_nothing)
{
    pickup_start(STAGE_STATION_SQUARE, 0.0F);
    leaving = TRUE;
    pickup_work.mode = EMBLEM_TAKEN;
    emblem_step(&pickup);
    CHECK_PTR(placement_killed, NULL);
    pickup_work.mode = EMBLEM_INIT;
    collision_count = 0;
    emblem_step(&pickup);
    CHECK_INT(collision_count, 0);
}

/* ---- the editor ----------------------------------------------------------- */

TEST(the_editor_turns_and_draws_without_a_label)
{
    pickup_start(STAGE_STATION_SQUARE, 0.0F);
    edit_mode = 1;
    editing = FALSE;
    pickup_work.ang.x = 0x40;
    pickup_work.ang.y = 0;
    pickup_work.mode = EMBLEM_WAIT;
    registers = 0;
    emblem_step(&pickup);
    CHECK_INT(pickup_work.ang.y, 0x40);
    CHECK_INT(tree_count, 1);
    CHECK_INT(print_count, 0);
    CHECK_INT(registers, 0);
    CHECK_INT(pickup_work.mode, EMBLEM_WAIT);
}

TEST(the_editor_labels_the_rows_and_the_id)
{
    static const struct {
        Float id;
        const char *text;
    } ids[] = {{0.0F, "0"},  {0.5F, "0"}, {1.0F, "1"}, {2.0F, "2"},
               {2.99F, "2"}, {3.0F, "3"}, {9.0F, "3"}, {-3.0F, "0"}};
    int i;

    edit_mode = 1;
    editing = TRUE;
    for (i = 0; i < 8; i++) {
        pickup_start(STAGE_STATION_SQUARE, ids[i].id);
        print_count = 0;
        emblem_step(&pickup);
        CHECK_INT(print_count, 10);
        CHECK_INT(prints[0].loc, NJM_LOCATION(17, 7));
        CHECK_STR(prints[2].text, "> POSITION");
        CHECK_INT(prints[3].loc, EDITOR_LABEL(EDITOR_ROW_ANG_X));
        CHECK_STR(prints[3].text, "> ROT RATE");
        CHECK_STR(prints[6].text, "> ID (0-3):");
        CHECK_INT(prints[7].loc, NJM_LOCATION(29, EDITOR_ROW_SCL_X));
        CHECK_STR(prints[7].text, ids[i].text);
        CHECK_INT(prints[9].loc, EDITOR_LABEL(EDITOR_ROW_SCL_Z));
    }
}

/* ---- the shine ------------------------------------------------------------- */

static struct task *shine_start(int emblems)
{
    struct task *task;
    int i;
    NJS_POINT3 pos = {10.0F, 0.0F, 0.0F};

    world_init();
    memset(saves, 0, sizeof saves[0]);
    save_slot = 0;
    for (i = 0; i < emblems; i++) {
        emblem_set(&saves[0], i);
    }
    task = shine_create(&pos);
    task->step(task);
    CHECK(task->step == shine_step);
    CHECK(task->draw == shine_draw);
    return task;
}

TEST(the_shine_starts_clear_and_counts)
{
    struct task *task = shine_start(37);
    struct shine_work *work = WORK(task);

    CHECK_INT(work->mode, SHINE_INIT);
    CHECK_FLOAT(work->scale, 1.0F);
    CHECK_FLOAT(work->alpha, 0.0F);
    task->step(task);
    CHECK_INT(work->mode, SHINE_COUNT);
    CHECK_INT(work->count, 37);
    CHECK_INT(sounds, 1);
    /* the step draws it, at its scale with its alpha */
    CHECK_INT(tree_count, 1);
    CHECK_PTR(trees[0], &emblem_object);
    CHECK_FLOAT(tree_x[0], 10.0F);
    CHECK_FLOAT(material_alpha, 0.0F);
    CHECK_INT(stub_calls("draw_attr_save"), 1);
    CHECK_INT(stub_calls("draw_attr_restore"), 1);
    CHECK_INT(_stack_size_, 1);
}

TEST(the_shine_shows_the_count_46_steps_facing_the_camera)
{
    struct task *task = shine_start(5);
    struct shine_work *work = WORK(task);
    int i;

    camera.pos.x = 10.0F;
    camera.pos.z = 50.0F;
    task->step(task);
    for (i = 0; i < 45; i++) {
        task->step(task);
        CHECK_INT(work->mode, SHINE_COUNT);
    }
    CHECK_INT(number_count, 45);
    CHECK_INT(number_values[0], 5);
    CHECK_INT(number_colors[0], COUNT_BRIGHT);
    /* straight ahead along z */
    CHECK_NEAR(work->ang.y, 0, 1);
    task->step(task);
    CHECK_INT(work->mode, SHINE_FADE);
    CHECK_INT(work->timer, 0);
    camera.pos.x = 60.0F;
    camera.pos.z = 0.0F;
    task->step(task);
    CHECK_NEAR(work->ang.y, 0x4000, 2);
}

TEST(the_shine_fades_growing_and_blinks_the_count)
{
    struct task *task = shine_start(9);
    struct shine_work *work = WORK(task);
    int steps = 0;

    task->step(task);
    work->mode = SHINE_FADE;
    work->timer = 0;
    number_count = 0;
    while (work->mode == SHINE_FADE && steps < 100) {
        task->step(task);
        steps++;
    }
    /* 0.02 at a time from 0 to -1 */
    CHECK(steps >= 50 && steps <= 51);
    CHECK_INT(work->mode, SHINE_DONE);
    CHECK_FLOAT(work->alpha, -1.0F);
    CHECK_PTR(killed, task);
    CHECK_INT(number_count, steps);
    /* dim from step 6 of each 12, bright from 12 */
    CHECK_INT(number_colors[4], COUNT_BRIGHT);
    CHECK_INT(number_colors[5], COUNT_DIM);
    CHECK_INT(number_colors[10], COUNT_DIM);
    CHECK_INT(number_colors[11], COUNT_BRIGHT);
    CHECK_INT(number_colors[17], COUNT_DIM);
    /* grown on all but the last */
    CHECK_NEAR(work->scale, 1.0F + 0.08F * (steps - 1), 1e-3);
    /* done, it only draws */
    task->step(task);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(material_alpha, 0.0F);
}

TEST(a_shine_leaving_does_nothing)
{
    struct task *task = shine_start(1);

    leaving = TRUE;
    task->step(task);
    CHECK_INT(WORK(task)->mode, SHINE_INIT);
    CHECK_INT(tree_count, 0);
}

TEST(a_shine_destroyed_while_dim_leaves_the_next_dim)
{
    struct task *task = shine_start(1);

    task->step(task);
    WORK(task)->mode = SHINE_FADE;
    WORK(task)->timer = 5;
    task->step(task);
    CHECK_INT(shine_number.color, COUNT_DIM);
    task = shine_start(2);
    task->step(task);
    task->step(task);
    CHECK_INT(number_colors[number_count - 1], COUNT_DIM);
}

TEST(no_shine_without_a_task)
{
    NJS_POINT3 pos = {0, 0, 0};

    pool_empty = TRUE;
    CHECK_PTR(shine_create(&pos), NULL);
}

/* ---- the count display -------------------------------------------------------- */

static struct task *display_start(int emblems)
{
    struct task *task;
    int i;

    memset(saves, 0, sizeof saves[0]);
    save_slot = 0;
    for (i = 0; i < emblems; i++) {
        emblem_set(&saves[0], i);
    }
    show_count_number.pos.x = 272.0F;
    task = emblem_start_count_display();
    return task;
}

TEST(the_display_starts_with_its_texture)
{
    struct task *task = display_start(3);

    CHECK(task != NULL);
    CHECK_INT(created_flags, TASK_WORK);
    CHECK_INT(created_level, 1);
    CHECK(task->step == show_count_step);
    CHECK(task->destructor == show_count_destroy);
    CHECK_INT(WORK(task)->mode, SHOW_INIT);
    CHECK_FLOAT(WORK(task)->pos.x, SCREEN_MIDDLE_X);
    CHECK_FLOAT(WORK(task)->pos.y, 256.0F);
    CHECK_STR(start_calls, "dlr");
    CHECK_PTR(loaded, &show_count_texlist);
    task->destructor(task);
    CHECK_PTR(released, &show_count_texlist);
}

TEST(the_display_without_a_task)
{
    pool_empty = TRUE;
    CHECK_PTR(display_start(3), NULL);
#ifdef SA_US
    /* the US release loads nothing */
    CHECK_STR(start_calls, "");
#else
    CHECK_STR(start_calls, "dlr");
#endif
}

TEST(the_display_shows_the_count_before_then_after)
{
    struct task *task = display_start(12);
    struct shine_work *work = WORK(task);
    int i;

    task->step(task);
    CHECK_INT(work->mode, SHOW_BEFORE);
    CHECK_INT(work->timer, 30);
    CHECK_FLOAT(work->fade, 1.0F);
    CHECK_INT(stub_calls("pad_disable"), 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(work->count, 12);
    CHECK_INT(number_values[0], 11);
    CHECK_FLOAT(number_x[0], 280.0F);
    for (i = 0; i < 29; i++) {
        task->step(task);
        CHECK_INT(work->mode, SHOW_BEFORE);
    }
    task->step(task);
    CHECK_INT(work->mode, SHOW_AFTER);
    CHECK_INT(work->timer, 90);
    CHECK_INT(number_values[number_count - 1], 12);
}

TEST(the_count_moves_left_for_more_digits)
{
    static const struct {
        int emblems;
        Float before;
        Float after;
    } counts[] = {{1, 272.0F, 272.0F},  {9, 272.0F, 272.0F},
                  {10, 272.0F, 280.0F}, {11, 280.0F, 280.0F},
                  {100, 280.0F, 288.0F}, {101, 288.0F, 288.0F},
                  {136, 288.0F, 288.0F}};
    int i;

    for (i = 0; i < 7; i++) {
        struct task *task;
        int s;

        task_count = 0;
        task = display_start(counts[i].emblems);
        task->step(task);
        CHECK_FLOAT(show_count_number.pos.x, counts[i].before);
        for (s = 0; s < 30; s++) {
            task->step(task);
        }
        CHECK_FLOAT(show_count_number.pos.x, counts[i].after);
        CHECK_INT(show_count_number.value, counts[i].emblems);
    }
}

TEST(the_new_count_blinks_then_fades)
{
    struct task *task = display_start(4);
    struct shine_work *work = WORK(task);
    int i;
    int steps = 0;

    task->step(task);
    work->mode = SHOW_AFTER;
    work->timer = 90;
    for (i = 0; i < 90; i++) {
        int timer;

        task->step(task);
        timer = 89 - i;
        CHECK_INT(number_colors[number_count - 1],
                  timer % 30 < 15 ? COUNT_BRIGHT : COUNT_DIM);
    }
    CHECK_INT(work->mode, SHOW_FADE);
    while (work->mode == SHOW_FADE && killed == NULL && steps < 100) {
        task->step(task);
        steps++;
    }
    /* 0.025 a step from 1 to 0 */
    CHECK(steps >= 40 && steps <= 41);
    CHECK_PTR(killed, task);
    CHECK_INT(stub_calls("pad_enable"), 1);
}

TEST(the_display_draws_a_veil_its_emblem_and_its_count)
{
    struct task *task = display_start(2);

    task->step(task);
    CHECK_INT(draws_2d, 1);
    CHECK_INT(quad_color, 0xbb080808);
    CHECK_FLOAT(quad_pri, -1.15F);
    CHECK_INT(sprites, 2);
    CHECK_FLOAT(sprite_alpha, 1.0F);
    CHECK_FLOAT(constant.a, 0.0F);
    CHECK_FLOAT(constant.r, 0.0F);
    CHECK_INT(number_count, 1);
    WORK(task)->mode = SHOW_FADE;
    task->step(task);
    CHECK_NEAR(sprite_alpha, 0.975F, 1e-6);
}

TEST(the_display_hold_draws_without_changing)
{
    struct task *task = display_start(2);

    task->step(task);
    WORK(task)->mode = SHOW_HOLD;
    WORK(task)->timer = 7;
    task->step(task);
    task->step(task);
    CHECK_INT(WORK(task)->timer, 7);
    CHECK_INT(sprites, 6);
}

TEST(a_hidden_hud_holds_the_display)
{
    struct task *task = display_start(2);

    hud_hidden = -1;
    task->step(task);
    task->step(task);
    CHECK_INT(WORK(task)->mode, SHOW_INIT);
    CHECK_INT(sprites, 0);
    hud_hidden = 1;
    task->step(task);
    CHECK_INT(WORK(task)->mode, SHOW_BEFORE);
}

#ifdef SA_US
TEST(us_an_event_ends_the_display)
{
    struct task *task = display_start(2);

    in_control = TRUE;
    task->step(task);
    CHECK_PTR(killed, task);
    CHECK_INT(WORK(task)->mode, SHOW_INIT);
    CHECK_INT(stub_calls("pad_enable"), 0);
}

TEST(us_draws_only_on_a_frames_first_step)
{
    struct task *task = display_start(2);

    frame_step = 2;
    task->step(task);
    CHECK_INT(WORK(task)->mode, SHOW_BEFORE);
    CHECK_INT(sprites, 0);
    CHECK_INT(number_count, 0);
}

TEST(us_the_display_starts_with_the_task_first)
{
    display_start(1);
    CHECK_STR(start_calls, "dlr");
}
#endif
