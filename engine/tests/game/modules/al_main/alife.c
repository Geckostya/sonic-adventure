/* modules/al_main/alife.c: the a-life's task, and its lists of entries */
#include "check.h"

#include "al_main/alife.c"

#include "src/object/objects.h"

#define ENTRIES 12

static struct unit bodies[ENTRIES];
static struct alife_entry entries[ENTRIES];
static int taken;
static Bool heap_full;
static int stage = STAGE_ALIFE_SS;
static int entrance, held, flag_asked, flag_set;
static Bool flag_is_set, no_records;
static struct chao record;
static int fogs_off;

void *heap_calloc(int count, int size)
{
    if (heap_full) {
        return NULL;
    }
    CHECK_INT(size, sizeof(struct alife_entry));
    CHECK(taken < ENTRIES);
    memset(&entries[taken], 0xcc, size);
    return &entries[taken++];
}

Sint8 stage_get_entrance(void)
{
    return entrance;
}

Uint16 stage_get_stage_act(void)
{
    return stage << 8 | 1;
}

int alife_get_garden(void)
{
    return 2;
}

int player_get_held_kind(Uint8 player)
{
    return held;
}

void player_set_held_kind(Uint8 player, Sint8 kind)
{
    held = kind;
}

void player_hand_task(Uint8 player, struct task *task)
{
    CHECK_PTR(task, &bodies[0].task);
    say("hand;");
}

Bool event_flag_check(int flag)
{
    flag_asked = flag;
    return flag_is_set;
}

void event_flag_set(int flag)
{
    flag_set = flag;
}

struct chao *chao_find_empty(void)
{
    return no_records ? NULL : &record;
}

void chao_init_egg(struct chao *chao)
{
    say("egg of %x;", (int)chao->flags); /* it may keep the color */
}

struct task *alife_chao_create(struct chao *chao)
{
    say("create;");
    return &bodies[0].task;
}

void chao_list_add(int garden, struct chao *chao)
{
    say("list %d;", garden);
}

void chao_set_id(struct chao *chao, int number)
{
    say("id %d;", number);
}

void njFogDisable(void)
{
    fogs_off++;
}

static struct alife_entry *add(int category, int kind, Float x, Float radius)
{
    struct unit *unit = &bodies[taken];

    unit_init(unit);
    unit->body.work.pos.x = x;
    CHECK_INT(alife_entry_add(&unit->task, category, kind, radius), TRUE);
    CHECK_PTR(unit->task.extra, &entries[taken - 1]);
    return unit->task.extra;
}

TEST(each_list_keeps_its_own)
{
    struct alife_entry *(*const lists[])(void) = {
        alife_get_chao_list, alife_get_animal_list, alife_get_place_list,
        alife_get_call_list};
    int (*const counts[])(void) = {alife_get_chao_count, alife_get_animal_count,
                                   alife_get_place_count, alife_get_call_count};
    struct alife_entry *in[4][3];
    int i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            in[i][j] = add(i, 7, 0.0F, 1.0F);
        }
    }
    for (i = 0; i < 4; i++) {
        CHECK_INT(counts[i](), 3);
        CHECK_PTR(lists[i](), in[i][2]); /* the newest first */
        CHECK_PTR(in[i][2]->next, in[i][1]);
        CHECK_PTR(in[i][1]->next, in[i][0]);
        CHECK_PTR(in[i][0]->next, NULL);
        CHECK_PTR(in[i][0]->prev, in[i][1]);
        CHECK_PTR(in[i][2]->prev, NULL);
        /* from the middle, the head and what is left */
        alife_entry_remove(in[i][1]);
        CHECK_PTR(in[i][2]->next, in[i][0]);
        CHECK_PTR(in[i][0]->prev, in[i][2]);
        alife_entry_remove(in[i][2]);
        CHECK_PTR(lists[i](), in[i][0]);
        CHECK_PTR(in[i][0]->prev, NULL);
        CHECK_INT(counts[i](), 1);
        alife_entry_remove(in[i][0]);
        CHECK_PTR(lists[i](), NULL);
        CHECK_INT(counts[i](), 0);
        CHECK_INT(counts[(i + 1) & 3](), i == 3 ? 0 : 3);
    }
    alife_entry_remove(NULL);
}

TEST(an_entry_starts_clean)
{
    struct alife_entry *entry = add(ALIFE_PLACES, 9, 0.0F, 2.5F);

    CHECK_INT(entry->category, ALIFE_PLACES);
    CHECK_INT(entry->kind, 9);
    CHECK_FLOAT(entry->radius, 2.5F);
    CHECK_INT(entry->flags, 0);
    CHECK_INT(entry->hit_count, 0);
    CHECK_PTR(entry->hits[3], NULL);
    CHECK_PTR(entry->task, &bodies[0].task);
    heap_full = TRUE;
    CHECK_INT(alife_entry_add(&bodies[1].task, 0, 0, 1.0F), FALSE);
    CHECK_PTR(bodies[1].task.extra, NULL);
    CHECK_INT(alife_get_chao_count(), 0);
}

TEST(a_category_unknown_goes_unlisted)
{
    struct alife_entry *entry = add(4, 0, 0.0F, 1.0F);

    alife_entry_remove(entry);
    CHECK_INT(alife_chao_count + alife_animal_count + alife_place_count +
                  alife_call_count,
              0);
}

TEST(two_touch_within_their_radii)
{
    struct alife_entry *a = add(ALIFE_CHAO, 1, 0.0F, 1.0F);
    struct alife_entry *b = add(ALIFE_PLACES, 2, 3.0F, 2.0F);

    entries_update();
    CHECK_INT(a->flags | b->flags, 0);
    b->task->work->pos.x = 2.9F;
    entries_update();
    CHECK_INT(a->flags, ENTRY_TOUCHING);
    CHECK_INT(b->flags, ENTRY_TOUCHING);
    CHECK_INT(a->hit_count, 1);
    CHECK_PTR(a->hits[0], b);
    CHECK_PTR(b->hits[0], a);
    b->task->work->pos.y = 0.8F;
    entries_update();
    CHECK_INT(a->flags | b->flags | a->hit_count, 0);
    CHECK_PTR(a->hits[0], NULL);
    b->task->work->pos.y = 0.0F;
    b->task->work->pos.z = 0.8F;
    entries_update();
    CHECK_INT(a->flags, 0);
}

TEST(only_chao_touch_others)
{
    struct alife_entry *in[4][2];
    int i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            in[i][j] = add(i, 0, i == 0 ? 50.0F : 0.0F, 1.0F);
        }
    }
    entries_update();
    for (i = 1; i < 4; i++) {
        CHECK_INT(in[i][0]->hit_count, 0);
    }
    CHECK_INT(in[0][0]->hit_count, 1); /* each other, once */
    CHECK_INT(in[0][1]->hit_count, 1);
    in[0][0]->task->work->pos.x = 0.0F;
    entries_update();
    CHECK_INT(in[0][1]->hit_count, 0);
    /* it keeps the first four: animals, then places, the newest first */
    CHECK_INT(in[0][0]->hit_count, ENTRY_HITS);
    CHECK_PTR(in[0][0]->hits[0], in[1][1]);
    CHECK_PTR(in[0][0]->hits[1], in[1][0]);
    CHECK_PTR(in[0][0]->hits[2], in[2][1]);
    CHECK_PTR(in[0][0]->hits[3], in[2][0]);
    CHECK_PTR(in[3][0]->hits[0], in[0][0]); /* though the calls keep it */
}

TEST(what_hits_marks_the_other)
{
    struct alife_entry *a = add(ALIFE_CHAO, 0, 0.0F, 1.0F);
    struct alife_entry *b = add(ALIFE_ANIMALS, 0, 0.0F, 1.0F);

    a->flags = ENTRY_HITTING;
    entries_update();
    CHECK_INT(a->flags, ENTRY_HITTING | ENTRY_TOUCHING);
    CHECK_INT(b->flags, ENTRY_HIT | ENTRY_TOUCHING);
    a->flags = 0;
    b->flags = ENTRY_HITTING;
    entries_update();
    CHECK_INT(a->flags, ENTRY_HIT | ENTRY_TOUCHING);
    CHECK_INT(b->flags, ENTRY_HITTING | ENTRY_TOUCHING);
}

TEST(the_first_of_a_kind_it_touches)
{
    static struct alife_chao pet;
    struct alife_entry *a = add(ALIFE_CHAO, 0, 0.0F, 1.0F);
    struct alife_entry *b = add(ALIFE_PLACES, 5, 0.0F, 1.0F);
    struct alife_entry *c = add(ALIFE_PLACES, 5, 0.0F, 1.0F);
    struct alife_entry *d = add(ALIFE_ANIMALS, 6, 0.0F, 1.0F);

    pet.task = a->task;
    CHECK_PTR(alife_entry_touching(NULL, &pet, 5), NULL);
    entries_update();
    CHECK_PTR(alife_entry_touching(NULL, &pet, 5), c);
    CHECK_PTR(alife_entry_touching(NULL, &pet, 6), d);
    CHECK_PTR(alife_entry_touching(NULL, &pet, 7), NULL);
    alife_entry_remove(c);
    entries_update();
    CHECK_PTR(alife_entry_touching(NULL, &pet, 5), b);
}

static struct task *the_task(void)
{
    return &MADE(0)->task;
}

static void step(void)
{
    alife_step(the_task());
}

TEST(the_task_starts_in_three_steps)
{
    struct alife_entry *a, *b;

    world_begin();
    a = add(ALIFE_CHAO, 0, 0.0F, 1.0F);
    alife_create();
    CHECK_INT(alife_chao_count, 0);
    CHECK_PTR(alife_chao_list, NULL);
    CHECK_PTR(the_task()->step, alife_step);
    a = add(ALIFE_CHAO, 0, 0.0F, 1.0F);
    b = add(ALIFE_CHAO, 0, 0.0F, 1.0F);
    alife_mark_count = 9;
    alife_fruit_count = 9;
    character = alife_character = CHARACTER_AMY;
    PLAYER_VARS(player_work[0])->character = CHARACTER_AMY;
    step();
    CHECK_INT(alife_garden, 2);
    CHECK_INT(alife_mark_count | alife_fruit_count | alife_character, 0);
    alife_draw(the_task());
    CHECK_INT(fogs_off, 1);
    step();
    CHECK_FLOAT(player_work[0]->pos.x, 5000.0F);
    CHECK_INT(alife_character, 0);
    step();
    CHECK_FLOAT(player_work[0]->pos.x, 2.38F);
    CHECK_INT(alife_character, 3);
    CHECK_INT(stub_calls("chao_clear_carried"), 1);
    CHECK_INT(a->hit_count, 0);
    step();
    CHECK_INT(a->hit_count, 1);
    CHECK_INT(b->hit_count, 1);
    CHECK_INT(stub_calls("status_step"), 4);
    the_task()->destructor(the_task());
}

TEST(each_player_has_its_like)
{
    static const int characters[] = {CHARACTER_SONIC,    CHARACTER_TAILS,
                                     CHARACTER_KNUCKLES, CHARACTER_AMY,
                                     CHARACTER_E102,     CHARACTER_BIG};
    int i;

    world_begin();
    for (i = 0; i < 6; i++) {
        PLAYER_VARS(player_work[0])->character = characters[i];
        garden_set_character();
        CHECK_INT(alife_character, i);
    }
    alife_character = 0;
    PLAYER_VARS(player_work[0])->character = CHARACTER_TIKAL;
    garden_set_character();
    CHECK_INT(alife_character, 0);
}

TEST(a_player_starts_at_its_entrance)
{
    static const struct {
        int stage, entrance;
        Float x;
        Angle turn;
    } starts[] = {
        {STAGE_ALIFE_SS, 0, 2.38F, 0xc354},
        {STAGE_ALIFE_SS, 1, 158.6F, 0x81b8},
        {STAGE_ALIFE_SS, 2, 0.0F, 0x3f7d},
        {STAGE_ALIFE_SS, 3, 2.38F, 0xc354},
        {STAGE_ALIFE_SS, -1, 2.38F, 0xc354},
        {STAGE_ALIFE_EG, 1, 113.0F, 0xe3a7},
        {STAGE_ALIFE_EG, 3, -272.3F, 0x250},
        {STAGE_ALIFE_MR, 1, 199.2F, 0x5d75},
        {STAGE_ALIFE_MR, 2, 74.8F, 0x12bf},
        {0, 1, 158.6F, 0x81b8},
    };
    int i;

    world_begin();
    for (i = 0; i < 10; i++) {
        stage = starts[i].stage;
        entrance = starts[i].entrance;
        player_work[0]->ang.x = player_work[0]->ang.z = 5;
        garden_place_player();
        CHECK_FLOAT(player_work[0]->pos.x, starts[i].x);
        CHECK_INT(player_work[0]->ang.y, starts[i].turn);
        CHECK_INT(player_work[0]->ang.x | player_work[0]->ang.z, 0);
    }
}

TEST(an_egg_brought_in_joins_the_garden)
{
    static const int eggs[][3] = {
        {HELD_GOLD_EGG, CHAO_GOLD, FLAG_GOLD_EGG_IN},
        {HELD_SILVER_EGG, CHAO_PAL, FLAG_SILVER_EGG_IN},
        {HELD_BLACK_EGG, CHAO_BEGG, FLAG_BLACK_EGG_IN}};
    int i;

    world_begin();
    alife_garden = 2;
    for (i = 0; i < 3; i++) {
        /* one that came in before does nothing, nor one with no room */
        held = eggs[i][0];
        flag_is_set = TRUE;
        garden_take_egg();
        CHECK_INT(flag_asked, eggs[i][2]);
        flag_is_set = FALSE;
        no_records = TRUE;
        garden_take_egg();
        no_records = FALSE;
        CHECK_INT(held, eggs[i][0]);
        CHECK_LOG("%s", "");
        record.flags = 0;
        record.garden = 0;
        garden_take_egg();
        CHECK_LOG("egg of %x;create;list 2;hand;id 0;", eggs[i][1]);
        CHECK_INT(flag_set, eggs[i][2]);
        CHECK_INT(held, 0);
        CHECK_INT(record.garden, 2);
    }
    held = 1;
    garden_take_egg();
    CHECK_LOG("%s", "");
}
