/* src/chao/chao.c: the Chao records, the gardens' lists of them, and the row
 * of animals, on the real heap and task system. rand gives the numbers a test
 * scripts, and then its last again */
#include "check.h"

#include "chao/chao.c"

#include "src/smoke/smoke.h"

#define DRAWS 64

static int draws[DRAWS];
static int draw_count, draw_next;
static Uint16 stage;
static Bool loads; /* alife_load finds a file */
static int load_fill; /* and it holds this many Chao */
static int sprites;
static Float sprite_x[ANIMAL_ICONS], sprite_scale[ANIMAL_ICONS];
static int released, released_kinds[ANIMAL_ICONS + 1];
static NJS_POINT3 released_pos;
static NJS_VECTOR released_velocity;

/* rand returns each fraction of a turn's range in order, then the last */
int rand(void)
{
    int draw = draws[draw_next];

    if (draw_next < draw_count - 1) {
        draw_next++;
    }
    return draw;
}

static void script(int count, const Float *fractions)
{
    int i;

    for (i = 0; i < count; i++) {
        draws[i] = (int)(fractions[i] * (Float)RAND_MAX);
    }
    draw_count = count;
    draw_next = 0;
}

static void always(Float fraction)
{
    script(1, &fraction);
}

Uint16 stage_get_stage_act(void)
{
    return stage;
}

int alife_load(void)
{
    int i;

    for (i = 0; i < load_fill; i++) {
        chao_records[i].type = CHAO_CHILD;
        chao_records[i].garden = GARDEN_EGG_CARRIER;
    }
    return loads;
}

void njDrawSprite2D(NJS_SPRITE *sprite, int n, float pri, Uint32 attr)
{
    CHECK(sprites < ANIMAL_ICONS);
    sprite_x[sprites] = sprite->p.x;
    sprite_scale[sprites] = sprite->sx;
    CHECK_FLOAT(sprite->sx, sprite->sy);
    CHECK_FLOAT(sprite->p.y, ICON_Y);
    sprites++;
}

static void setup(void)
{
    smoke_boot();
    always(0.0F);
    stage = 0x0100;
    loads = FALSE;
    load_fill = 0;
    sprites = released = 0;
    hud_hidden = 0;
    records_cleared = 0;
    memset(garden_lists, 0, sizeof garden_lists);
    chao_reset();
}

static int list_length(int garden)
{
    struct chao_node *node;
    int length = 0;

    for (node = chao_get_list(garden); node != NULL; node = node->next) {
        length++;
        CHECK(length <= CHAO_COUNT);
    }
    return length;
}

/* count Chao in garden, in the next empty records */
static void put(int garden, int count)
{
    while (count-- > 0) {
        struct chao *chao = chao_find_empty();

        CHECK(chao != NULL);
        chao->type = CHAO_STANDARD;
        chao->garden = garden;
    }
}

TEST(reset_empties_the_records_and_the_carried_chao)
{
    int i;

    setup();
    put(0, 3);
    chao_set_carried(&chao_records[1]);
    chao_set_carried_to(2);
    CHECK_PTR(chao_get_carried(), &chao_records[1]);
    CHECK_INT(chao_get_carried_to(), 2);
    animal_icon_add(3);
    chao_reset();
    CHECK_PTR(chao_get_carried(), NULL);
    CHECK_INT(chao_get_carried_to(), -1);
    CHECK_INT(icon_count, 0);
    CHECK_INT(icon_row_request, FALSE);
    for (i = 0; i < CHAO_COUNT; i++) {
        CHECK_INT(chao_get_records()[i].type, CHAO_NOTHING);
    }
    for (i = 0; i < ANIMAL_ICONS; i++) {
        CHECK_INT(animal_icons[i].kind, -1);
    }
}

TEST(reset_keeps_the_file_data)
{
    setup();
    memset(chao_get_file_data(), 0x5a, CHAO_FILE_DATA_SIZE);
    chao_reset();
    CHECK_INT(chao_get_file_data()[0], 0x5a);
    CHECK_INT(chao_get_file_data()[CHAO_FILE_DATA_SIZE - 1], 0x5a);
    CHECK_INT(fun_8c02616c(), 0);
}

TEST(find_empty_takes_the_first)
{
    setup();
    CHECK_PTR(chao_find_empty(), &chao_records[0]);
    chao_records[0].type = CHAO_NOTHING; /* the US release made it a child */
    put(0, 5);
    CHECK_PTR(chao_find_empty(), &chao_records[5]);
    chao_records[2].type = CHAO_NOTHING;
    CHECK_PTR(chao_find_empty(), &chao_records[2]);
}

#ifdef SA_US
TEST(find_empty_clears_what_it_finds)
{
    setup();
    chao_records[0].id = 7;
    CHECK_PTR(chao_find_empty(), &chao_records[0]);
    CHECK_INT(chao_records[0].id, 0);
    CHECK_INT(chao_records[0].type, CHAO_CHILD);
}
#else
/* the US release writes through NULL here, so only JP can be full */
TEST(find_empty_with_every_record_full)
{
    setup();
    put(1, CHAO_COUNT);
    CHECK_PTR(chao_find_empty(), NULL);
    CHECK_PTR(chao_make(NULL, NULL), NULL);
    CHECK_PTR(chao_make(&chao_records[0], &chao_records[1]), NULL);
    CHECK_PTR(chao_make(&chao_records[0], NULL), &chao_records[0]);
}
#endif

TEST(lists_and_counts_out_of_range_are_empty)
{
    setup();
    put(0, 1);
    chao_list_all();
    CHECK_PTR(chao_get_list(-1), NULL);
    CHECK_PTR(chao_get_list(GARDEN_COUNT), NULL);
    CHECK_INT(chao_count(-1), 0);
    CHECK_INT(chao_count(GARDEN_COUNT), 0);
    CHECK(chao_get_list(0) != NULL);
}

TEST(count_goes_by_the_records)
{
    setup();
    put(0, 2);
    put(1, 3);
    put(2, 4);
    CHECK_INT(chao_count(0), 2);
    CHECK_INT(chao_count(1), 3);
    CHECK_INT(chao_count(2), 4);
    chao_records[0].garden = GARDEN_COUNT; /* no garden holds it */
    CHECK_INT(chao_count(0), 1);
    CHECK_INT(chao_recount_all(), TRUE);
    chao_reset();
    CHECK_INT(chao_recount_all(), FALSE);
}

static void clock_set(int month, int day, int hour, int minute, int second);

TEST(id_from_the_clock)
{
    struct chao chao;

    setup();
    clock_set(2, 3, 4, 5, 6);
    chao_set_id(&chao, 7);
    CHECK_INT(chao.id,
              ((2 * 31 + 3) * 86400 + 4 * 3600 + 5 * 60 + 6) * 100 + 7);
    always(1.0F);
    chao_set_id(&chao, 0);
    CHECK_INT(chao.id,
              ((2 * 31 + 3) * 86400 + 4 * 3600 + 5 * 60 + 6) * 100 + 60 + 5);
}

static SYS_RTC_DATE the_clock;

static void clock_set(int month, int day, int hour, int minute, int second)
{
    the_clock.month = month;
    the_clock.day = day;
    the_clock.hour = hour;
    the_clock.minute = minute;
    the_clock.second = second;
}

Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    *date = the_clock;
    return 0;
}

TEST(a_new_eggs_least_and_most)
{
    struct chao chao;
    int i;

    setup();
    memset(&chao, 0xff, sizeof chao);
    chao_init_egg(&chao);
    CHECK_INT(chao.type, CHAO_EGG);
    CHECK_INT(chao.hp, 1000);
    CHECK_INT(chao.hp_max, 1000);
    CHECK_INT(chao.life, 100);
    CHECK_INT(chao.kind, 100);
    CHECK_INT(chao.agres, 100);
    CHECK_INT(chao.curio, 100);
    CHECK_INT(chao.charm, 90);
    CHECK_INT(chao.points.swim, SKILL_DRAWS * POINTS_PER_DRAW);
    CHECK_INT(chao.points.power, 0);
    CHECK_INT(chao.skills.fly, 0);
    CHECK_INT(chao.name[0], 0);
    CHECK_INT(chao.name[CHAO_NAME_SIZE - 1], 0);
    CHECK_INT(chao.mark_c, 'C');
    CHECK_INT(chao.mark_h, 'H');
    CHECK_INT(chao.mark_a, 'A');
    CHECK_INT(chao.mark_o, 'O');
    CHECK_INT(chao.flags, 0xffff & ~CHAO_DELETE_EXEC);
    CHECK_INT(chao.garden, 0xff); /* keeps its garden */
    for (i = 0; i < CHAO_PARTS; i++) {
        CHECK_INT(chao.parts[i], -1);
    }
    always(1.0F);
    chao_init_egg(&chao);
    CHECK_INT(chao.hp, 1999);
    CHECK_INT(chao.life, 179);
    CHECK_INT(chao.kind, -100);
    CHECK_INT(chao.agres, -100);
    CHECK_INT(chao.curio, -100);
    CHECK_INT(chao.charm, 109);
    CHECK_INT(chao.breed, 19);
    CHECK_INT(chao.sleep, 199);
    CHECK_INT(chao.points.swim, 0);
    CHECK_INT(chao.points.power, SKILL_DRAWS * POINTS_PER_DRAW);
}

static struct chao grown(int type)
{
    struct chao chao;

    memset(&chao, 0, sizeof chao);
    chao.type = type;
    chao.h_pos = 1.0F;
    chao.v_pos = 1.0F;
    chao.growth = 1.0F;
    chao.hp_max = 2000;
    chao.skills.swim = 9000;
    chao.skills.fly = 55;
    return chao;
}

TEST(reborn_leans_the_way_of_its_type)
{
    static const struct {
        int type;
        Float h, v; /* at rand's least */
    } cases[] = {
        {CHAO_SWIM, 0.1F, -0.4F},    {CHAO_FLY, 0.1F, 0.4F},
        {CHAO_RUN, 0.4F, 0.1F},      {CHAO_POWER, -0.4F, 0.1F},
        {CHAO_STANDARD, 0.1F, 0.1F}, {CHAO_CHAOS, 0.1F, 0.1F},
    };
    int i;

    setup();
    for (i = 0; i < 6; i++) {
        struct chao chao = grown(cases[i].type);

        chao_reborn(&chao);
        CHECK_INT(chao.type, CHAO_EGG);
        CHECK_NEAR(chao.h_pos, cases[i].h, 0.0001F);
        CHECK_NEAR(chao.v_pos, cases[i].v, 0.0001F);
        CHECK_NEAR(chao.growth, 0.4F, 0.0001F);
    }
}

TEST(reborn_keeps_a_tenth_and_caps_its_points)
{
    struct chao chao = grown(CHAO_STANDARD);

    setup();
    chao.parts[0] = 4;
    chao.generation = GENERATION_MAX - 1;
    chao_reborn(&chao);
    CHECK_INT(chao.parts[0], -1); /* a draw under a tenth loses the part */
    CHECK_INT(chao.skills.swim, 900);
    CHECK_INT(chao.skills.fly, 5);
    CHECK_INT(chao.points.swim, POINTS_MAX); /* 9000 and 10 draws of 100 */
    CHECK_INT(chao.points.fly, 55);
    CHECK_INT(chao.hp, 1200);
    CHECK_INT(chao.hp_max, 1200);
    CHECK_INT(chao.generation, GENERATION_MAX);
    chao_reborn(&chao);
    CHECK_INT(chao.generation, GENERATION_MAX);
    always(0.5F);
    chao = grown(CHAO_STANDARD);
    chao.parts[0] = 4;
    chao_reborn(&chao);
    CHECK_INT(chao.parts[0], 4);
    CHECK_INT(chao.hp, 1400);
    CHECK_INT(chao.generation, 1);
}

static void parents(struct chao *first, struct chao *second)
{
    int i;

    *first = grown(CHAO_SWIM);
    *second = grown(CHAO_FLY);
    first->hp_max = 1500;
    second->hp_max = 3000;
    second->skills.swim = 100;
    second->skills.power = 70;
    first->kind = first->agres = first->curio = 10;
    second->kind = second->agres = second->curio = -20;
    first->charm = 91;
    second->charm = 101;
    first->flags = CHAO_JEWEL | CHAO_GOLD;
    first->jewel = 1;
    second->flags = CHAO_BEGG;
    second->jewel = 2;
    for (i = 0; i < CHAO_PARTS; i++) {
        first->parts[i] = i;
        second->parts[i] = i + 8;
    }
}

TEST(a_bred_child_takes_after_both)
{
    struct chao first, second, child;
    int i;

    setup();
    parents(&first, &second);
    memset(&child, 0, sizeof child);
    chao_breed(&first, &second, &child);
    CHECK_INT(child.type, CHAO_EGG);
    /* the shipped code copies a parent's first part to every part */
    for (i = 0; i < CHAO_PARTS; i++) {
        CHECK_INT(child.parts[i], 0);
    }
    /* and averages the first's hp_max with itself */
    CHECK_INT(child.hp, 1100);
    CHECK_INT(child.skills.swim, 900); /* a tenth of the better parent's */
    CHECK_INT(child.skills.power, 7);
    CHECK_INT(child.points.swim, POINTS_MAX);
    CHECK_INT(child.points.power, 70);
    CHECK_NEAR(child.growth, 0.4F, 0.0001F);
    CHECK_INT(child.kind, 10);
    CHECK_INT(child.charm, 91);
    CHECK_INT(child.jewel, 1);
    CHECK_INT(child.flags, CHAO_JEWEL | CHAO_GOLD | CHAO_BEGG);
    CHECK_INT(child.generation, 0);
}

TEST(a_bred_child_at_the_other_end)
{
    struct chao first, second, child;
    int i;

    setup();
    always(1.0F);
    parents(&first, &second);
    memset(&child, 0, sizeof child);
    child.charm = 33;
    chao_breed(&first, &second, &child);
    for (i = 0; i < CHAO_PARTS; i++) {
        CHECK_INT(child.parts[i], 8);
    }
    CHECK_INT(child.hp, 1300);
    CHECK_INT(child.points.power, 70 + SKILL_DRAWS * POINTS_PER_DRAW);
    CHECK_INT(child.kind, -100);
#ifdef SA_US
    CHECK_INT(child.charm, 109);
#else
    CHECK_INT(child.charm, 33); /* JP drops the number it draws */
#endif
    CHECK_INT(child.flags, 0);
    CHECK_INT(child.jewel, 1); /* the jewel stays without its flag */
}

TEST(a_child_of_plain_parents_keeps_its_jewel)
{
    struct chao first, second, child;

    setup();
    parents(&first, &second);
    first.flags = 0;
    memset(&child, 0, sizeof child);
    child.jewel = 3;
    chao_breed(&first, &second, &child);
    CHECK_INT(child.jewel, 3);
    second.flags = CHAO_JEWEL;
    chao_breed(&first, &second, &child);
    CHECK_INT(child.jewel, 2);
}

TEST(make_breeds_revives_or_lays)
{
    struct chao first, second;
    struct chao *made;

    setup();
    parents(&first, &second);
    made = chao_make(&first, &second);
    CHECK_PTR(made, &chao_records[0]);
    CHECK_INT(made->skills.swim, 900);
    CHECK_PTR(chao_make(&first, NULL), &first);
    CHECK_INT(first.generation, 1);
    made = chao_make(NULL, &second);
    CHECK_PTR(made, &chao_records[1]);
    CHECK_INT(made->skills.swim, 0);
}

TEST(remove_unlinks_past_the_head)
{
    struct chao *chao = chao_records;

    setup();
    put(1, 3);
    chao_list_all(); /* each goes to the head: 2, 1, 0 */
    chao_recount_all();
    chao_list_remove(&chao[1]);
    CHECK_INT(list_length(1), 2);
    CHECK_PTR(chao_get_list(1)->next->chao, &chao[0]);
    CHECK_INT(garden_counts[1], 2);
    /* one not on its garden's list changes nothing */
    chao[1].garden = 0;
    chao_list_remove(&chao[1]);
    CHECK_INT(garden_counts[0], 0);
    CHECK_INT(list_length(1), 2);
}

TEST(remove_at_the_head_drops_the_rest)
{
    setup();
    put(1, 3);
    chao_list_all();
    chao_recount_all();
    chao_list_remove(&chao_records[2]);
    /* as shipped: the head stays and all after it go */
    CHECK_INT(list_length(1), 1);
    CHECK_PTR(chao_get_list(1)->chao, &chao_records[2]);
    CHECK_INT(garden_counts[1], 2);
    garden_counts[1] = 0;
    chao_list_remove(&chao_records[2]);
    CHECK_INT(garden_counts[1], 255); /* a byte's clamp at 0 never holds */
}

TEST(move_takes_it_off_its_list_and_onto_none)
{
    setup();
    put(0, 3);
    chao_list_all();
    CHECK_INT(chao_move(&chao_records[0], 2), TRUE);
    CHECK_INT(chao_records[0].garden, 2);
    CHECK_INT(list_length(0), 2);
    CHECK_INT(list_length(2), 0);
    CHECK_INT(chao_move(&chao_records[0], 1), FALSE); /* on no list now */
    CHECK_INT(chao_records[0].garden, 2);
    /* the head goes to the garden but stays listed */
    CHECK_INT(chao_move(&chao_records[2], 1), TRUE);
    CHECK_INT(list_length(0), 2);
}

TEST(gardens_with_no_chao_get_two_eggs_each)
{
    int garden;

    setup();
    chao_gardens_init();
    for (garden = 0; garden < GARDEN_COUNT; garden++) {
        CHECK_INT(list_length(garden), NEW_EGGS);
        CHECK_INT(chao_count(garden), NEW_EGGS);
        CHECK_INT(chao_get_list(garden)->number, garden * 2);
    }
    CHECK_INT(chao_records[0].type, CHAO_EGG);
}

TEST(gardens_take_the_records_then_the_file_then_eggs)
{
    setup();
    put(2, 4);
    loads = TRUE;
    load_fill = 3;
    chao_gardens_init();
    CHECK_INT(list_length(2), 4);
    CHECK_INT(list_length(1), 0);

    setup();
    loads = TRUE;
    load_fill = 3;
    chao_gardens_init();
    CHECK_INT(list_length(1), 3);
    CHECK_INT(list_length(0), 0);

    setup();
    loads = TRUE; /* an empty file */
    chao_gardens_init();
    CHECK_INT(list_length(0), NEW_EGGS);
}

TEST(records_never_cleared_are_emptied_first)
{
    setup();
    memset(chao_records, 0, sizeof chao_records); /* as at boot: children */
    records_cleared = 0;
    chao_gardens_init();
    CHECK_INT(chao_count(0), NEW_EGGS);
    CHECK_INT(records_cleared, 1);
}

static int garden_after(int in_stage, int from, int a, int b, int c, int listed)
{
    struct chao_node *node;
    int i, garden = -1;

    setup();
    put(from, 1); /* records' 0, the list's last */
    chao_reset();
    put(0, a);
    put(1, b);
    put(2, c);
    stage = in_stage << 8;
    chao_gardens_init();
    node = chao_get_list(from);
    for (i = 0; i < listed; i++) {
        node = node->next;
    }
    garden = node->chao->garden;
    return garden;
}

TEST(a_crowded_garden_sends_one_away)
{
    CHECK_INT(garden_after(STAGE_ALIFE_SS, 0, 9, 7, 0, 0), 1);
    CHECK_INT(garden_after(STAGE_ALIFE_SS, 0, 9, 8, 0, 0), 2);
    CHECK_INT(garden_after(STAGE_ALIFE_EG, 1, 0, 9, 7, 0), 2);
    CHECK_INT(garden_after(STAGE_ALIFE_EG, 1, 0, 9, 8, 0), 0);
    CHECK_INT(garden_after(STAGE_ALIFE_MR, 2, 7, 0, 9, 0), 0);
    CHECK_INT(garden_after(STAGE_ALIFE_MR, 2, 8, 0, 9, 0), 1);
    /* eight is no crowd, and any other stage counts as Station Square */
    CHECK_INT(garden_after(STAGE_ALIFE_SS, 0, 8, 0, 0, 0), 0);
    CHECK_INT(garden_after(1, 0, 9, 0, 0, 0), 1);
    CHECK_INT(garden_after(STAGE_ALIFE_SS, 1, 0, 12, 0, 0), 1);
}

TEST(any_of_the_first_six_may_go)
{
    struct chao_node *node;
    int i;

    setup();
    put(0, 9);
    stage = STAGE_ALIFE_SS << 8;
    always(1.0F);
    chao_gardens_init();
    node = chao_get_list(0);
    for (i = 0; i < 9; i++, node = node->next) {
        CHECK_INT(node->chao->garden, i == 5 ? 1 : 0);
    }
}

TEST(the_lists_task_frees_its_nodes)
{
    setup();
    chao_gardens_init();
    CHECK(task_levels[2] != NULL);
    CHECK(task_levels[2]->destructor == NULL);
    task_step_all();
    CHECK(task_levels[2]->destructor == chao_lists_free);
    task_step_all();
    CHECK_INT(task_levels[2]->work->mode, LISTS_KEEP);
}

TEST(a_full_row_drops_its_oldest)
{
    int i;

    setup();
    for (i = 0; i < ANIMAL_ICONS; i++) {
        animal_icon_add(i);
    }
    CHECK_INT(icon_count, ANIMAL_ICONS);
    CHECK_INT(animal_icons[0].kind, 0);
    animal_icons[1].scale = 1.5F;
    animal_icon_add(12);
    CHECK_INT(icon_count, ANIMAL_ICONS);
    CHECK_INT(animal_icons[0].kind, 1);
    CHECK_FLOAT(animal_icons[0].scale, 1.5F);
    CHECK_INT(animal_icons[ANIMAL_ICONS - 1].kind, 12);
    CHECK_FLOAT(animal_icons[ANIMAL_ICONS - 1].scale, ICON_NEW_SCALE);
    CHECK_INT(icon_row_request, TRUE);
}

static struct icon_row_work *row(void)
{
    struct task *task = task_levels[2];

    CHECK(task != NULL);
    return (struct icon_row_work *)task->work;
}

TEST(the_row_slides_in_stays_and_slides_out)
{
    int i;

    setup();
    animal_icons_create();
    task_step_all();
    task_step_all();
    CHECK_INT(row()->mode, ROW_WAIT);
    CHECK_INT(sprites, 0);
    animal_icon_add(3);
    animal_icon_add(-1); /* an empty icon draws nothing */
    animal_icon_add(4);
    task_step_all();
    CHECK_INT(row()->mode, ROW_SLIDE_IN);
    CHECK_INT(icon_row_request, FALSE);
    task_step_all();
    CHECK_INT(sprites, 2);
    CHECK_FLOAT(sprite_x[0], ICON_RIGHT + 380.0F);
    CHECK_FLOAT(sprite_x[1], ICON_RIGHT + 380.0F - 2 * ICON_GAP);
    CHECK_NEAR(sprite_scale[0], ICON_NEW_SCALE * ICON_SPRITE_SCALE, 0.0001F);
    for (i = 0; i < 100; i++) {
        sprites = 0;
        task_step_all();
    }
    CHECK_NEAR(sprite_x[0], ICON_RIGHT, 0.01F);
    CHECK_NEAR(sprite_scale[0], ICON_SPRITE_SCALE, 0.0001F);
    CHECK_INT(row()->slide, NJM_DEG_ANG(90));
    for (i = 0; row()->mode == ROW_SLIDE_IN; i++) {
        CHECK(i < 200);
        sprites = 0;
        task_step_all();
    }
    CHECK_INT(i, ROW_STAY + 2 - 101);
    for (i = 0; row()->mode == ROW_SLIDE_OUT; i++) {
        CHECK(i < 200);
        sprites = 0;
        task_step_all();
    }
    CHECK_INT(i, 0x4000 / 0x200);
    CHECK_INT(row()->mode, ROW_WAIT);
}

TEST(a_request_while_it_shows_restarts_the_stay)
{
    setup();
    animal_icons_create();
    task_step_all();
    animal_icon_add(3);
    task_step_all();
    row()->timer = ROW_STAY;
    animal_icon_add(4);
    task_step_all();
    CHECK_INT(row()->mode, ROW_SLIDE_IN);
    CHECK_INT(row()->timer, 0);
}

TEST(a_hidden_hud_draws_no_row)
{
    setup();
    hud_hidden = -1;
    animal_icons_create();
    task_step_all();
    animal_icon_add(3);
    task_step_all();
    task_step_all();
    CHECK_INT(sprites, 0);
    CHECK_INT(row()->mode, ROW_SLIDE_IN);
}

void alife_animal_create(NJS_POINT3 *pos, NJS_VECTOR *velocity, Angle ang,
                         Sint8 kind)
{
    CHECK(released <= ANIMAL_ICONS);
    released_kinds[released++] = kind;
    released_pos = *pos;
    released_velocity = *velocity;
}

TEST(a_garden_releases_the_row_newest_first_and_ends)
{
    int i;

    setup();
    stage = STAGE_ALIFE_EG << 8;
    animal_icon_add(3);
    animal_icon_add(-1);
    animal_icon_add(5);
    icon_row_request = FALSE;
    animal_icons_create();
    task_step_all();
    for (i = 0; i <= RELEASE_DELAY; i++) {
        task_step_all();
        CHECK_INT(row()->mode, RELEASE_WAIT);
    }
    task_step_all();
    CHECK_INT(row()->mode, RELEASE_GO);
    /* the step that ends the wait runs icon_row_step on the new mode, which
     * counts one of the gap */
    for (i = 0; i < RELEASE_GAP; i++) {
        sprites = 0;
        task_step_all();
        CHECK_INT(released, 0);
        CHECK_INT(sprites, 2);
    }
    sprites = 0;
    task_step_all();
    CHECK_INT(released, 1);
    CHECK_INT(released_kinds[0], 5);
    CHECK_FLOAT(released_pos.x, 20.0F);
    CHECK_FLOAT(released_pos.y, 5.0F);
    CHECK_NEAR(released_velocity.y, 1.2F, 0.0001F);
    for (i = 0; i < 60 && task_levels[2] != NULL; i++) {
        sprites = 0;
        task_step_all();
    }
    CHECK_INT(released, 2); /* the empty icon releases nothing */
    CHECK_INT(released_kinds[1], 3);
    CHECK_INT(icon_count, 0);
    CHECK_PTR(task_levels[2], NULL);
}
