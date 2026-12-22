/* src/object/download.c: the items and the mission of a card's event file.
 * the tests build a file as a card would hold it, summed and encrypted */
#include "check.h"

#include "object/download.c"

#include "fakes/dreamcast_memory.h"
#include "fakes/xmtrx.h"

#define ITEMS 8

int us_language_8c754bfc;

static NJS_MATRIX stack[8];
static struct task root, tasks[ITEMS], clear_task;
static struct task_work root_work, clear_work, player;
static struct item_work works[ITEMS];
static int made, clears, clear_kills, root_made, root_destroys;
static NJS_MODEL file_model, sign_model;
static NJS_MATERIAL file_material, sign_material;
static NJS_OBJECT file_object, world_object;
static int newest, read_result, reads;
static char name_read[16];
static struct console_record console;
static int character, stage_act, activity, rings_held, rings_added;
static Bool in_range, in_view, in_event;
static NJS_POINT3 range_at;
static Float range_radius;
static int mails, mail_mission, mail_time;
static int shown, shown_language, sounds, beeps, sound_bank, sound_number;
static int fades, fade_stage, fade_act;
static const char *shown_page;
static int world_adds, world_removes, world_frees;
static PDS_PERIPHERAL pad;

/* the file as the test writes it, plain */
static struct {
    int header[16];
    int mission, characters, areas;
    struct item_entry entries[ITEMS];
    char text[(MESSAGES + 2) * MESSAGE_SIZE];
    char textures[16], sound[16], model[16];
} file;
static Bool spoil_sum;
#define READS_NOTHING 1 /* read_result for a file of length 0 */

#define OFFSET(member) (640 + (int)((char *)&file.member - (char *)&file))

int card_newest_download(int drive)
{
    CHECK_INT(drive, save_drive);
    return newest;
}

int save_read_file(char *name)
{
    int *words = (int *)WORK_AREA;
    const signed char *body = (const signed char *)&file + 64;
    int sum = 0;
    int i;

    reads++;
    memcpy(name_read, name, sizeof name_read);
    if (read_result < 0) {
        return read_result;
    }
    if (read_result == READS_NOTHING) {
        file.header[11] = -1; /* the sum of no bytes */
        memcpy(words, &file, sizeof file);
        return 0;
    }
    for (i = 0; i < (int)sizeof file - 64; i++) {
        sum += body[i];
    }
    file.header[11] = ~sum + (spoil_sum ? 1 : 0);
    memcpy(words, &file, sizeof file);
    for (i = 0; i < (int)sizeof file / 4; i++) {
        words[i] ^= (int)(0x5a455441U ^ ((unsigned)i * 0x4e414e41U));
    }
    return sizeof file;
}

#ifdef SA_US
Sint32 kbCfgIni(Sint32 which)
{
    CHECK_INT(which, 0);
    return 0;
}
#else
void kbCfgIni(Sint32 which)
{
    CHECK_INT(which, 0);
}
#endif

void *kbCfgGetId(void)
{
    return &console;
}

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage_act;
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 3);
    if (step == mission_clear_step) {
        clears++;
        memset(&clear_work, 0, sizeof clear_work);
        clear_task.work = &clear_work;
        return &clear_task;
    }
    CHECK_PTR(step, download_step);
    root_made++;
    memset(&root, 0, sizeof root);
    memset(&root_work, 0, sizeof root_work);
    root.work = &root_work;
    return &root;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = &tasks[made];

    CHECK_INT(flags, TASK_WORK | TASK_FORCE);
    CHECK_PTR(parent, &root);
    CHECK(made < ITEMS);
    memset(task, 0, sizeof *task);
    memset(&works[made], 0, sizeof works[made]);
    task->work = (struct task_work *)&works[made++];
    task->step = step;
    return task;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &root);
    root_destroys++;
    if (task->destructor != NULL) {
        task->destructor(task);
    }
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &clear_task);
    clear_kills++;
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    range_at = *pos;
    range_radius = radius;
    return in_range;
}

int knuckles_get_activity(int slot)
{
    CHECK_INT(slot, 0);
    return activity;
}

int ring_count(void)
{
    return rings_held;
}

void ring_add(int count)
{
    rings_added += count;
}

Bool save_write_mission_mail(int unused, int mission, int time)
{
    CHECK_INT(unused, 0);
    mails++;
    mail_mission = mission;
    mail_time = time;
    return TRUE;
}

#ifdef SA_US
void bitmap_show_pages_language(char **pages)
{
    shown++;
    shown_language = (int)(size_t)pages[0];
    shown_page = pages[1];
    CHECK_PTR(pages[2], NULL);
}
#else
void bitmap_show_pages(char **pages)
{
    shown++;
    shown_page = pages[0];
    CHECK_PTR(pages[1], NULL);
}
#endif

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_BEEP);
    CHECK_INT(id | priority | volume, 0);
    beeps++;
    return 0;
}

void sound_play_bank(Uint8 bank, Uint8 number)
{
    sounds++;
    sound_bank = bank;
    sound_number = number;
}

void stage_fade_to(Uint8 stage, Uint8 act)
{
    fades++;
    fade_stage = stage;
    fade_act = act;
}

Bool event_in_control(void)
{
    return in_event;
}

static struct {
    void *from;
    const NJS_TEXLIST *texlist;
    int count;
} loads[4];
static int texture_loads, texture_frees, sound_loads, model_loads;
static void *sound_from, *model_from, *model_to;

Sint32 njLoadTexturePvmMemory(Uint8 *from, NJS_TEXLIST *texlist)
{
    loads[texture_loads].from = from;
    loads[texture_loads].texlist = texlist;
    loads[texture_loads++].count = (int)texlist->nbTexture;
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    texture_frees++;
    return 1;
}

SOUND_DONE sound_download(void *data)
{
    sound_loads++;
    sound_from = data;
}

Sint32 prs_decompress(void *from, void *to)
{
    model_loads++;
    model_from = from;
    model_to = to;
    *(NJS_OBJECT **)to = &file_object;
    return 0;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_object, 0xff, sizeof world_object);
    return &world_object;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_object);
    CHECK_INT(world_removes, world_frees + 1);
    world_frees++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_SOLID);
    CHECK_PTR(object, &world_object);
    world_adds++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    world_removes++;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 100.0F);
    return in_view;
}

/* the draws */
static int draws;
static NJS_OBJECT *drawn;
static const NJS_TEXLIST *drawn_texlist, *texlist_now;
static int drawn_texture;
static Float drawn_alpha, alpha_now;
static NJS_POINT3 drawn_at, drawn_tip;

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texlist_now = texlist;
    return 1;
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    CHECK_FLOAT(color->r, 0.0F);
    CHECK_FLOAT(color->g, 0.0F);
    CHECK_FLOAT(color->b, 0.0F);
    alpha_now = color->a;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F}, tip = {1.0F, 2.0F, 3.0F};

    draws++;
    drawn = object;
    drawn_texlist = texlist_now;
    drawn_texture = (int)object->model->mats->attr_texId;
    drawn_alpha = alpha_now;
    njCalcPoint(NULL, &zero, &drawn_at);
    njCalcPoint(NULL, &tip, &drawn_tip);
}

/* the hud: what each cell last showed this step */
#define PRINTS 32
static struct {
    Int loc;
    int value; /* -1 for words */
    Uint32 color;
} prints[PRINTS];
static int print_count;
static Uint32 text_color;

static void print_note(Int loc, int value)
{
    CHECK(print_count < PRINTS);
    prints[print_count].loc = loc;
    prints[print_count].value = value;
    prints[print_count++].color = text_color;
}

void text_set_color(Uint32 color)
{
    text_color = color;
}

void text_print(Int loc, const char *string)
{
    print_note(loc, -1);
}

void text_print_number(Int loc, Int value, Int digits)
{
    CHECK_INT(digits, 2);
    print_note(loc, (int)value);
}

/* the number at x, y, -1 for words or -2 for nothing */
static int shown_at(int x, int y)
{
    int i;

    for (i = print_count - 1; i >= 0; i--) {
        if (prints[i].loc == NJM_LOCATION(x, y)) {
            return prints[i].value;
        }
    }
    return -2;
}

static Uint32 color_at(int x, int y)
{
    int i;

    for (i = print_count - 1; i >= 0; i--) {
        if (prints[i].loc == NJM_LOCATION(x, y)) {
            return prints[i].color;
        }
    }
    return 0;
}

struct print {
    int x, y, value;
    Uint32 color;
};

/* the prints of this step, in order */
static void check_prints(const struct print *expected, int count)
{
    int i;

    CHECK_INT(print_count, count);
    for (i = 0; i < count; i++) {
        CHECK_INT(prints[i].loc, NJM_LOCATION(expected[i].x, expected[i].y));
        CHECK_INT(prints[i].value, expected[i].value);
        CHECK_INT((Sint32)prints[i].color, (Sint32)expected[i].color);
    }
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

/* a file for every character and area, with mission 77 and no items */
static void setup(void)
{
    static Bool mapped;

    if (!mapped) {
        mapped = TRUE;
        dreamcast_map(0x0cd00000U, 0x10000);
        dreamcast_map(0x8cca0000U, 0x10000);
    }
    memset(&file, 0, sizeof file);
    file.header[0] = OFFSET(mission);
    file.header[2] = OFFSET(text);
    file.header[4] = OFFSET(textures);
    file.header[7] = OFFSET(sound);
    file.header[9] = OFFSET(model);
    file.mission = 77;
    file.characters = 0x111111;
    file.areas = 7;
    spoil_sum = FALSE;
    newest = 0x1fe;
    read_result = 0;
    console.area = '1';
    character = CHARACTER_SONIC;
    stage_act = 0x0c02;
    player_work[0] = &player;
    memset(&player, 0, sizeof player);
    per_info[0] = &pad;
    pad.press = 0;
    file_object.model = &file_model;
    file_model.mats = &file_material;
    square_object.model = narrow_object.model = &sign_model;
    sign_model.mats = &sign_material;
    in_range = in_event = FALSE;
    in_view = TRUE;
    made = clears = clear_kills = root_made = root_destroys = reads = 0;
    mails = shown = sounds = beeps = fades = draws = rings_added = 0;
    texture_loads = texture_frees = sound_loads = model_loads = 0;
    world_adds = world_removes = world_frees = print_count = 0;
    us_language_8c754bfc = 0;
    njInitMatrix(stack, 8, 0);
    download_reset();
    download_running = FALSE;
}

static struct item_entry *item_add(int kind)
{
    struct item_entry *entry = &file.entries[file.header[1]++];

    entry->stage = 0x0c;
    entry->act = 2;
    entry->scale[0] = entry->scale[1] = entry->scale[2] = 10;
    entry->model = MODEL_SQUARE;
    entry->kind = (Uint8)kind;
    entry->radius = 15;
    return entry;
}

TEST(a_files_name)
{
    setup();
    download_start();
    CHECK_STR(name_read, "SONICADV_1FE");
    CHECK_INT(root_made, 1);
    CHECK_INT(files_read[0], TRUE);
    CHECK_INT(mission_kept, 77);
    newest = 0xabc;
    download_start();
    CHECK_STR(name_read, "SONICADV_ABC");
    newest = 0x200;
    download_start();
    CHECK_STR(name_read, "SONICADV_200");
    reads--;
    newest = 0;
    dat_8c751494 = 7;
    download_start();
    CHECK_INT(dat_8c751494, 0);
    CHECK_STR(name_read, "SONICADV_000");
    CHECK_INT(reads, 3);
    newest = -1;
    download_start();
    CHECK_INT(reads, 3);
    CHECK_INT(files_read[0], FALSE);
    CHECK_INT(mission_kept, 0);
}

/* the length is all that's read: the byte at its end counts, and those past
 * it don't, nor change */
TEST(a_file_ends_at_its_length)
{
    int *past = (int *)(WORK_AREA + sizeof file);

    setup();
    item_add(0);
    item_add(0);
    file.header[1] = 1;
    file.mission = 1;
    file.model[15] = 5;
    *past = 0x05050505;
    download_start();
    CHECK_INT(files_read[0], TRUE);
    CHECK_INT(*past, 0x05050505);
    CHECK_INT(made, 1);
    CHECK_INT(mission_kept, 1);
}

TEST(a_file_of_no_length_reads_as_it_lies)
{
    setup();
    read_result = READS_NOTHING;
    download_start();
    CHECK_INT(files_read[0], TRUE);
    CHECK_INT(mission_kept, 77);
}

TEST(a_file_that_reads_badly_adds_nothing)
{
    setup();
    item_add(0);
    read_result = -1;
    download_start();
    CHECK_INT(files_read[0], FALSE);
    read_result = 0;
    spoil_sum = TRUE;
    download_start();
    CHECK_INT(files_read[0], FALSE);
    CHECK_INT(made, 0);
    spoil_sum = FALSE;
    file.sound[3] = -100; /* the sum takes signed bytes */
    download_start();
    CHECK_INT(files_read[0], TRUE);
    CHECK_INT(made, 1);
}

TEST(a_file_admits_characters_and_areas)
{
    static const int bits[][2] = {
        {CHARACTER_SONIC, 0x1},      {CHARACTER_TAILS, 0x10},
        {CHARACTER_KNUCKLES, 0x100}, {CHARACTER_E102, 0x1000},
        {CHARACTER_AMY, 0x10000},    {CHARACTER_BIG, 0x100000}};
    int i;

    for (i = 0; i < 6; i++) {
        setup();
        character = bits[i][0];
        file.characters = bits[i][1];
        download_start();
        CHECK_INT(mission_kept, 77);
        setup();
        character = bits[i][0];
        file.characters = ~bits[i][1];
        download_start();
        CHECK_INT(mission_kept, 0);
        CHECK_INT(files_read[0], FALSE);
    }
    for (i = 0; i < 3; i++) {
        setup();
        console.area = (char)('0' + i);
        file.areas = 1 << i;
        download_start();
        CHECK_INT(mission_kept, 77);
        setup();
        console.area = (char)('0' + i);
        file.areas = ~(1 << i);
        download_start();
        CHECK_INT(mission_kept, 0);
    }
    /* what the masks don't know is let in */
    setup();
    character = CHARACTER_EGGMAN;
    console.area = '9';
    file.characters = file.areas = 0;
    download_start();
    CHECK_INT(mission_kept, 77);
}

TEST(a_missions_progress_carries_over)
{
    setup();
    download_start();
    mission_state = MISSION_RUNNING;
    mission_time = 500;
    mission_limit = 600;
    items_needed = 3;
    items_taken[2] = 5;
    download_start();
    CHECK_INT(mission_time, 500);
    CHECK_INT(items_taken[2], 5);
    CHECK_INT(mission_state, MISSION_RUNNING);
    file.mission = 78;
    download_start();
    CHECK_INT(mission_kept, 78);
    CHECK_INT(mission_time, 0);
    CHECK_INT(mission_limit, 0);
    CHECK_INT(items_needed, 0);
    CHECK_INT(items_taken[2], 0);
    CHECK_INT(mission_state, MISSION_NONE);
    mission_time = 500;
    file.mission = 0;
    download_start();
    CHECK_INT(files_read[0], TRUE);
    CHECK_INT(mission_kept, 0);
    CHECK_INT(mission_time, 0);
}

TEST(a_second_mission_is_refused)
{
    setup();
    download_start();
    CHECK_INT(download_read(save_read_file("SONICADV_001\0\0\0")), FALSE);
    CHECK_INT(mission_kept, 77);
}

TEST(the_items_of_this_act)
{
    struct item_entry *entry;

    setup();
    item_add(0)->stage = 0x0b;
    item_add(0)->act = 1;
    entry = item_add(ITEM_GOAL);
    entry->scale[0] = 5;
    entry->scale[1] = -20;
    entry->scale[2] = 127;
    entry->spin[0] = 1;
    entry->spin[1] = -2;
    entry->spin[2] = 3;
    entry->model = 129;
    entry->texture = 0x1f;
    entry->unk_0a = 200;
    entry->number = 200;
    entry->message = 7;
    entry->radius = 250;
    entry->arg1 = 11;
    entry->arg2 = 12;
    entry->ang[0] = 0x1000;
    entry->ang[1] = -0x2000;
    entry->ang[2] = 0x3000;
    entry->x = -100;
    entry->y = 32000;
    entry->z = 300;
    item_add(ITEM_COUNTED)->number = 9;
    download_start();
    CHECK_INT(made, 2);
    CHECK_INT(items_in_act, TRUE);
    check_point(&works[0].pos, -100.0F, 32000.0F, 300.0F);
    check_point(&works[0].scl, 0.5F, -2.0F, 12.7F);
    CHECK_INT(works[0].ang.x, 0x1000);
    CHECK_INT(works[0].ang.y, -0x2000);
    CHECK_INT(works[0].ang.z, 0x3000);
    CHECK_INT(works[0].spin[0], 1);
    CHECK_INT(works[0].spin[1], -2);
    CHECK_INT(works[0].spin[2], 3);
    CHECK_INT(works[0].model, 129);
    CHECK_INT(works[0].texture, 0x1f);
    CHECK_INT(works[0].unk_0a, 200);
    CHECK_INT(works[0].kind, ITEM_GOAL);
    CHECK_INT(works[0].radius, 250);
    CHECK_INT(works[0].info.message, 7);
    CHECK_INT(works[0].info.number, 200);
    CHECK_INT(works[0].info.arg1, 11);
    CHECK_INT(works[0].info.arg2, 12);
    CHECK_INT(items_needed, 200); /* the goal's, not the last's */
    CHECK_PTR(tasks[0].step, download_item_step);
    stage_act = 0x0c03;
    download_start();
    CHECK_INT(items_in_act, FALSE);
    CHECK_INT(made, 2);
}

/* the messages */

static void message_write(int number, const char *text)
{
    memcpy(&file.text[number * MESSAGE_SIZE], text, strlen(text));
    if (file.header[3] <= number) {
        file.header[3] = number + 1;
    }
}

/* two bytes a character, of which a 't' or 'n' first is a byte alone */
TEST(the_messages_tabs_and_lines)
{
    setup();
    message_write(0, "tatnbnnxtn");
    message_write(1, "antt");
    download_start();
    /* t | a t | n | b n | n | x t | n */
    CHECK_STR(messages[0], "\tat\nbn\nxt\n");
    CHECK_STR(messages[1], "an\t\t");
    CHECK_INT(messages_loaded[1], TRUE);
    CHECK_INT(messages_loaded[2], FALSE);
}

TEST(the_messages_past_the_most)
{
    setup();
    message_write(MESSAGES - 1, "zz");
    message_write(MESSAGES + 1, "qq");
    files_read[0] = 99;
    download_start();
    CHECK_STR(messages[MESSAGES - 1], "zz");
    CHECK_INT(messages_loaded[MESSAGES - 1], TRUE);
}

#ifdef SA_US
TEST(an_english_files_marks)
{
    setup();
    message_write(0, "tn~@~a@nt");
    newest = 500;
    us_language_8c754bfc = 1;
    download_start();
    CHECK_STR(messages[0], "tn\t\n\ta\nnt");
    us_language_8c754bfc = 0;
    download_start();
    CHECK_STR(messages[0], "\t\n~@~a@n\t");
    us_language_8c754bfc = 1;
    newest = 499;
    download_start();
    CHECK_STR(messages[0], "\t\n~@~a@n\t");
}
#endif

/* what the file loads, and only for an act with an item */
TEST(the_files_loads)
{
    int bank;

    for (bank = 0; bank <= 3; bank++) {
        setup();
        file.header[5] = bank;
        file.header[6] = 9;
        file.header[8] = bank;
        file.header[10] = bank;
        download_start();
        CHECK_INT(texture_loads, 0);
        CHECK_INT(sound_loads, 0);
        CHECK_INT(model_loads, bank == 1 || bank == 2);
        CHECK_INT(models_loaded[0], bank == 1);
        CHECK_INT(models_loaded[1], bank == 2);
        item_add(0);
        texture_loads = sound_loads = model_loads = 0;
        download_start();
        CHECK_INT(texture_loads, bank == 1 || bank == 2);
        CHECK_INT(banks_loaded[0], bank == 1);
        CHECK_INT(banks_loaded[1], bank == 2);
        CHECK_INT(sound_loads, bank == 1);
        if (bank == 1 || bank == 2) {
            CHECK_PTR(loads[0].from, WORK_AREA + OFFSET(textures) - 640);
            CHECK_PTR(loads[0].texlist,
                      bank == 1 ? &bank_a_texlist : &bank_b_texlist);
            CHECK_INT(loads[0].count, 9);
            CHECK_PTR(model_from, WORK_AREA + OFFSET(model) - 640);
            CHECK_PTR(model_to,
                      bank == 1 ? (void *)0x8cca4000U : (void *)0x8cca6000U);
            CHECK_PTR(bank == 1 ? file_model_a : file_model_b, &file_object);
        }
        if (bank == 1) {
            CHECK_PTR(sound_from, WORK_AREA + OFFSET(sound) - 640);
        }
        /* each loads once an act */
        download_load_textures(NULL, bank, 1);
        download_load_sound(NULL, bank);
        download_load_model(NULL, bank);
        CHECK_INT(texture_loads, bank == 1 || bank == 2);
        CHECK_INT(sound_loads, bank == 1);
        CHECK_INT(model_loads, bank == 1 || bank == 2);
    }
}

TEST(the_downloads_end)
{
    setup();
    download_start();
    download_end();
    CHECK_INT(root_destroys, 0); /* it never ran */
    download_start();
    download_step(&root);
    CHECK_PTR(root.draw, download_draw);
    CHECK_INT(download_running, TRUE);
    banks_loaded[0] = banks_loaded[1] = TRUE;
    models_loaded[0] = models_loaded[1] = sound_loaded = TRUE;
    download_end();
    CHECK_INT(root_destroys, 1);
    CHECK_INT(texture_frees, 2);
    CHECK_INT(banks_loaded[0] | banks_loaded[1], FALSE);
    CHECK_INT(models_loaded[0] | models_loaded[1], FALSE);
    CHECK_INT(sound_loaded, FALSE);
    CHECK_INT(download_running, FALSE);
    CHECK_PTR(download_task, NULL);
    download_end();
    CHECK_INT(root_destroys, 1);
    /* a start ends one that runs */
    download_start();
    download_step(&root);
    download_start();
    CHECK_INT(root_destroys, 2);
    CHECK_INT(texture_frees, 2);
    CHECK_INT(download_running, FALSE);
}

TEST(only_what_is_loaded_is_let_go)
{
    int bank;

    for (bank = 0; bank < 2; bank++) {
        setup();
        download_start();
        banks_loaded[bank] = models_loaded[bank] = TRUE;
        download_destroy(&root);
        CHECK_INT(texture_frees, 1);
        CHECK_INT(banks_loaded[bank], FALSE);
        CHECK_INT(models_loaded[bank], FALSE);
    }
}

/* the hud */

static void hud_step(void)
{
    print_count = 0;
    download_step(&root);
}

static void setup_running(void)
{
    setup();
    download_start();
    hud_step();
    mission_state = MISSION_RUNNING;
    mission_limit = 7200;
    hud_steps = 0;
}

TEST(the_hud_shows_a_mission)
{
    setup();
    download_start();
    hud_step();
    hud_step();
    CHECK_INT(stub_calls("task_step_children"), 1);
    CHECK_INT(print_count, 0);
    mission_state = MISSION_RUNNING;
    in_event = TRUE;
    hud_step();
    CHECK_INT(print_count, 0);
    CHECK_INT(mission_time, 0);
    in_event = FALSE;
    mission_time = 3724;
    mission_limit = 7200;
    hud_steps = 0;
    hud_step();
    CHECK_INT(mission_time, 3725);
    CHECK_INT(shown_at(31, 26), 1);
    CHECK_INT(shown_at(34, 26), 2);
    CHECK_INT(shown_at(37, 26), 8);
    CHECK(color_at(31, 26) == 0xf0b0e0f0);
    CHECK_INT(shown_at(31, 23), -1);
    /* the limit, a second and a hundredth over */
    CHECK_INT(shown_at(31, 24), 2);
    CHECK_INT(shown_at(34, 24), 1);
    CHECK_INT(shown_at(37, 24), 1);
    CHECK_INT(hud_steps, 1);
}

TEST(the_hud_counts_the_items)
{
    setup_running();
    items_taken[0] = 1;
    items_taken[1] = 0x80000001;
    items_taken[3] = 0x80000000;
    items_needed = 7;
    hud_steps = 0xff;
    hud_step();
    CHECK_INT(shown_at(31, 24), 2);
    hud_step();
    CHECK_INT(shown_at(31, 24), -1);
    CHECK_INT(shown_at(34, 24), 4);
    CHECK_INT(shown_at(37, 24), 7);
    CHECK_INT(shown_at(31, 26), 0);
    hud_steps = 0x1ff;
    hud_step();
    CHECK_INT(shown_at(34, 24), 4);
    hud_step();
    CHECK_INT(shown_at(31, 24), 2);
}

TEST(the_huds_two_pages)
{
    static const struct print limit[] = {
        {31, 25, -1, 0xf0f0c040}, {31, 26, -1, 0xf080e0f0},
        {35, 25, -1, 0xf0f04000}, {31, 26, 1, 0xf0b0e0f0},
        {34, 26, 2, 0xf0b0e0f0},  {37, 26, 15, 0xf0b0e0f0},
        {31, 23, -1, 0xf0f0f040}, {31, 24, -1, 0xf040f060},
        {31, 24, 2, 0xf060f080},  {34, 24, 1, 0xf060f080},
        {37, 24, 1, 0xf060f080}};
    static const struct print count[] = {
        {31, 25, -1, 0xf0f0c040}, {31, 26, -1, 0xf080e0f0},
        {35, 25, -1, 0xf0f04000}, {31, 26, 1, 0xf0b0e0f0},
        {34, 26, 2, 0xf0b0e0f0},  {37, 26, 16, 0xf0b0e0f0},
        {31, 23, -1, 0xf0f0f040}, {31, 24, -1, 0xf040f060},
        {34, 24, 0, 0xf050c0f0},  {37, 24, 7, 0xf050c0f0}};

    setup_running();
    mission_time = 3728;
    items_needed = 7;
    hud_step();
    check_prints(limit, 11);
    CHECK(text_color == 0xf0ffffff);
    hud_steps = 0x100;
    hud_step();
    check_prints(count, 10);
}

/* each item in the word and bit of its number */
TEST(the_hud_counts_each_item_once)
{
    int id;

    for (id = 0; id < COUNTED_ITEMS; id++) {
        setup_running();
        items_taken[id / 32] = (int)(1U << (id % 32));
        hud_steps = 0x100;
        hud_step();
        CHECK_INT(shown_at(34, 24), 1);
    }
}

TEST(the_time_goes_red_past_the_limit)
{
    setup_running();
    mission_limit = 100;
    mission_time = 99;
    hud_step();
    CHECK(color_at(34, 26) == 0xf0b0e0f0);
    hud_step();
    CHECK(color_at(34, 26) == 0xf0f06060);
    /* a cleared mission's time stands, and isn't red */
    mission_state = MISSION_CLEARED;
    hud_step();
    CHECK_INT(mission_time, 101);
    CHECK(color_at(34, 26) == 0xf0b0e0f0);
    CHECK_INT(shown_at(32, 25), -2);
}

TEST(the_time_beeps_each_minute_and_stops)
{
    setup_running();
    mission_time = 3598;
    hud_step();
    CHECK_INT(beeps, 0);
    hud_step();
    CHECK_INT(beeps, 1);
    CHECK_INT(shown_at(31, 26), 1);
    CHECK_INT(shown_at(34, 26), 0);
    CHECK_INT(shown_at(37, 26), 0);
    hud_step();
    CHECK_INT(beeps, 1);
    mission_time = 359998;
    hud_step();
    CHECK_INT(shown_at(31, 26), 99);
    CHECK_INT(shown_at(34, 26), 59);
    CHECK_NEAR((Float)shown_at(37, 26), 98.0F, 1.0F);
    hud_step();
    hud_step();
    CHECK_INT(mission_time, 360000);
    CHECK_INT(shown_at(31, 26), 99);
    CHECK_INT(shown_at(34, 26), 59);
    CHECK_INT(shown_at(37, 26), 99);
    CHECK_INT(beeps, 1);
}

/* a light runs along the label's 8 cells, 4 steps each */
TEST(a_light_runs_along_the_label)
{
    int i, x;

    setup_running();
    for (i = 1; i <= 64; i++) {
        hud_step();
        for (x = 0; x < 8; x++) {
            CHECK(color_at(31 + x, 25) == ((i / 4) % 8 == x ? 0xf0f04000
                                           : x == 0         ? 0xf0f0c040
                                                            : 0));
        }
        CHECK_INT(shown_at(33, 26), (i / 4) % 8 == 0 ? -1 : -2);
        CHECK_INT(shown_at(36, 26), (i / 4) % 8 == 0 ? -1 : -2);
    }
}

TEST(a_press_retries)
{
    static const struct print prompt[] = {{30, 23, -1, 0xf0a0f0a0},
                                          {30, 24, -1, 0xf080f080},
                                          {30, 24, -1, 0xf080f080}};
    int i;

    setup();
    pad.press = BUTTON_RETRY;
    download_draw(&root);
    CHECK_INT(print_count, 0);
    mission_state = MISSION_CLEARED;
    mission_time = 50;
    mission_limit = 60;
    items_taken[0] = items_taken[3] = 1;
    pad.press = ~BUTTON_RETRY;
    retry_draws = 0;
    for (i = 1; i <= 64; i++) {
        print_count = 0;
        download_draw(&root);
        check_prints(prompt, i & 16 ? 3 : 1);
    }
    CHECK_INT(mission_time, 50);
    frame_redrawing = TRUE;
    pad.press = BUTTON_RETRY;
    download_draw(&root);
    CHECK_INT(mission_time, 50);
    frame_redrawing = FALSE;
    download_draw(&root);
    CHECK_INT(mission_state, MISSION_NONE);
    CHECK_INT(mission_time, 0);
    CHECK_INT(mission_limit, 60);
    CHECK_INT(items_taken[0] | items_taken[3], 0);
}

/* the items' steps */

static struct item_work *item_setup(int kind, int number)
{
    int i;

    setup();
    item_add(kind)->number = (Uint8)number;
    file.entries[0].message = 5;
    file.entries[0].arg1 = 200;
    file.entries[0].arg2 = 150;
    for (i = 0; i < 6; i++) {
        message_write(i, "m");
    }
    file.header[5] = 1;
    file.header[6] = 1;
    download_start();
    download_item_step(&tasks[0]);
    CHECK_INT(works[0].mode, ITEM_WAIT);
    CHECK_INT(works[0].timer, 999);
    CHECK_PTR(tasks[0].draw, download_item_draw);
    CHECK_PTR(tasks[0].destructor, download_item_destroy);
    draws = 0;
    return &works[0];
}

static void touch(Bool in)
{
    in_range = in;
    download_item_step(&tasks[0]);
}

static void place_scale(struct item_work *item, Float x, Float y, Float z)
{
    item->scl.x = x;
    item->scl.y = y;
    item->scl.z = z;
}

TEST(a_far_item_skips_its_step)
{
    struct item_work *item = item_setup(0, 0);

    item->spin[0] = 1;
    player.pos.x = 600.0F;
    player.pos.z = 800.0F;
    touch(FALSE);
    CHECK_INT(item->ang.x, 16);
    player.pos.y = 30.0F;
    touch(FALSE);
    CHECK_INT(item->ang.x, 16);
}

TEST(an_item_with_the_player_far_from_the_origin)
{
    struct item_work *item;
    int axis;

    for (axis = 0; axis < 3; axis++) {
        item = item_setup(0, 0);
        item->spin[0] = 1;
        (&item->pos.x)[axis] = (&player.pos.x)[axis] = 600.0F;
        touch(FALSE);
        CHECK_INT(item->ang.x, 16);
    }
}

TEST(an_item_turns)
{
    struct item_work *item = item_setup(0, 0);

    item->spin[0] = 1;
    item->spin[1] = -2;
    item->spin[2] = 127;
    touch(FALSE);
    touch(FALSE);
    CHECK_INT(item->ang.x, 32);
    CHECK_INT(item->ang.y, -64);
    CHECK_INT(item->ang.z, 4064);
    CHECK_INT(draws, 2);
    CHECK_FLOAT(range_radius, 15.0F);
    item->mode = ITEM_GONE;
    touch(FALSE);
    CHECK_INT(item->ang.x, 32);
    CHECK_INT(draws, 2);
}

/* a touch does what the item's kind says and no more */
TEST(a_kind_does_its_own)
{
    struct item_work *item = item_setup(ITEM_SOUND, 0);

    touch(TRUE);
    CHECK_INT(item->touched, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(shown, 0);
    CHECK_INT(fades, 0);
    item_setup(ITEM_MESSAGE, 0);
    touch(TRUE);
    CHECK_INT(sounds, 0);
    CHECK_INT(shown, 1);
    /* one that has nothing to say yet makes no sound */
    item_setup(ITEM_GOAL | ITEM_SOUND, 3);
    mission_state = MISSION_RUNNING;
    touch(TRUE);
    CHECK_INT(sounds, 0);
    CHECK_INT(shown, 0);
}

TEST(a_goal_counts_each_item_once)
{
    static const struct {
        int taken0, taken1, needed;
        enum mission_state state;
    } goals[] = {{1, 0, 1, MISSION_CLEARED},
                 {1, 0, 2, MISSION_RUNNING},
                 {0, (int)0x80000000U, 1, MISSION_CLEARED},
                 {0, (int)0x80000000U, 2, MISSION_RUNNING}};
    int i;

    for (i = 0; i < 4; i++) {
        item_setup(ITEM_GOAL, goals[i].needed);
        mission_state = MISSION_RUNNING;
        items_taken[0] = goals[i].taken0;
        items_taken[1] = goals[i].taken1;
        touch(TRUE);
        CHECK_INT(mission_state, goals[i].state);
    }
}

/* each kind that is taken shrinks and gets its own scale back */
TEST(a_taken_items_scale_comes_back)
{
    static const int kinds[3] = {ITEM_START, ITEM_GOAL, ITEM_COUNTED};
    int i;

    for (i = 0; i < 3; i++) {
        struct item_work *item = item_setup(kinds[i], 0);

        mission_state = i == 0 ? MISSION_NONE : MISSION_RUNNING;
        place_scale(item, 2.0F, 3.0F, 4.0F);
        touch(TRUE);
        CHECK_INT(item->mode, ITEM_TAKEN);
        item->timer = 0;
        touch(TRUE);
        CHECK_INT(item->mode, ITEM_WAIT);
        check_point(&item->scl, 2.0F, 3.0F, 4.0F);
    }
}

/* once a touch, until no player is in reach */
TEST(a_touch_plays_shows_and_opens)
{
    struct item_work *item =
        item_setup(ITEM_SOUND | ITEM_MESSAGE | ITEM_DOOR, 0);

    touch(TRUE);
    touch(TRUE);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_bank, 200);
    CHECK_INT(sound_number, 150);
    CHECK_INT(shown, 1);
    CHECK_PTR(shown_page, messages[5]);
    CHECK_INT(fades, 1);
    CHECK_INT(fade_stage, 200);
    CHECK_INT(fade_act, 150);
    CHECK_INT(item->mode, ITEM_WAIT);
    touch(FALSE);
    touch(TRUE);
    CHECK_INT(sounds, 2);
    messages_loaded[5] = FALSE;
    touch(FALSE);
    touch(TRUE);
    CHECK_INT(shown, 2);
    CHECK_INT(sounds, 3);
}

#ifdef SA_US
TEST(an_english_files_message)
{
    item_setup(ITEM_MESSAGE, 0);
    message_write(21, "e");
    newest = 500;
    us_language_8c754bfc = 1;
    made = 0;
    download_start();
    download_item_step(&tasks[0]);
    touch(TRUE);
    CHECK_INT(shown, 1);
    CHECK_INT(shown_language, 1);
    CHECK_PTR(shown_page, messages[21]);
    download_number = 499;
    touch(FALSE);
    touch(TRUE);
    CHECK_INT(shown_language, 0);
    CHECK_PTR(shown_page, messages[5]);
}
#endif

TEST(a_start_starts_the_mission)
{
    struct item_work *item =
        item_setup(ITEM_START | ITEM_MESSAGE | ITEM_SOUND, 6);

    hud_steps = 50;
    item->scl.y = 2.0F;
    item->scl.z = 3.0F;
    item->pos.y = 4.0F;
    touch(TRUE);
    CHECK_INT(mission_state, MISSION_RUNNING);
    CHECK_INT(mission_limit, 3600);
    CHECK_INT(hud_steps, 0);
    CHECK_INT(shown, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(item->mode, ITEM_TAKEN);
    CHECK_INT(item->timer, 60);
    CHECK_FLOAT(taken_scale[0], 1.0F);
    CHECK_FLOAT(taken_scale[1], 2.0F);
    CHECK_FLOAT(taken_scale[2], 3.0F);
    CHECK_FLOAT(taken_y, 4.0F);
}

/* it shrinks over 61 steps, and comes back to wait out of play */
TEST(a_taken_item_shrinks_and_comes_back)
{
    struct item_work *item = item_setup(ITEM_START, 6);
    int i;

    touch(TRUE);
    touch(TRUE);
    check_point(&item->scl, 0.95F, 0.95F, 0.95F);
    CHECK_FLOAT(item->pos.y, 0.0F);
    CHECK_INT(draws, 2);
    for (i = 0; i < 59; i++) {
        touch(TRUE);
        CHECK_INT(item->mode, ITEM_TAKEN);
    }
    CHECK_NEAR(item->scl.y, 0.0461F, 0.001F);
    touch(TRUE);
    CHECK_INT(item->mode, ITEM_WAIT);
    CHECK_INT(item->timer, 999);
    check_point(&item->scl, 1.0F, 1.0F, 1.0F);
    draws = 0;
    touch(TRUE);
    CHECK_INT(draws, 0);
}

TEST(a_dug_item_rises_first)
{
    struct item_work *item = item_setup(ITEM_DUG | ITEM_START, 6);
    int i;

    touch(TRUE); /* only Knuckles digs */
    CHECK_INT(item->mode, ITEM_WAIT);
    character = CHARACTER_KNUCKLES;
    activity = KNUCKLES_DIGGING_OUT + 1;
    touch(TRUE);
    CHECK_INT(item->mode, ITEM_WAIT);
    CHECK_INT(item->timer, 999);
    CHECK_INT(draws, 0); /* it shows only once taken */
    character = CHARACTER_SONIC;
    activity = KNUCKLES_DIGGING_OUT;
    touch(TRUE);
    CHECK_INT(item->mode, ITEM_WAIT);
    character = CHARACTER_KNUCKLES;
    touch(FALSE);
    CHECK_INT(item->mode, ITEM_WAIT);
    CHECK_INT(item->timer, 180);
    touch(TRUE);
    CHECK_INT(item->mode, ITEM_TAKEN);
    CHECK_INT(item->timer, 180);
    CHECK_INT(draws, 1);
    for (i = 0; i < 60; i++) {
        touch(TRUE);
    }
    CHECK_NEAR(item->pos.y, 36.0F, 0.01F);
    for (i = 0; i < 60; i++) {
        touch(TRUE);
    }
    CHECK_NEAR(item->pos.y, 36.0F, 0.01F);
    CHECK_FLOAT(item->scl.x, 1.0F);
    touch(TRUE);
    CHECK_NEAR(item->scl.x, 0.95F, 0.001F);
    for (i = 0; i < 60; i++) {
        touch(TRUE);
    }
    CHECK_INT(item->mode, ITEM_WAIT);
    CHECK_FLOAT(item->pos.y, 0.0F);
}

TEST(a_dug_goal_and_counted_item_rise_too)
{
    struct item_work *item = item_setup(ITEM_DUG | ITEM_GOAL, 0);

    character = CHARACTER_KNUCKLES;
    activity = KNUCKLES_DIGGING_OUT;
    mission_state = MISSION_RUNNING;
    touch(TRUE);
    CHECK_INT(item->mode, ITEM_TAKEN);
    CHECK_INT(item->timer, 180);
    item = item_setup(ITEM_DUG | ITEM_COUNTED, 0);
    character = CHARACTER_KNUCKLES;
    mission_state = MISSION_RUNNING;
    touch(TRUE);
    CHECK_INT(item->mode, ITEM_TAKEN);
    CHECK_INT(item->timer, 180);
}

TEST(a_goal_needs_its_items)
{
    struct item_work *item = item_setup(ITEM_GOAL | ITEM_MESSAGE, 2);

    touch(TRUE); /* out of play before the mission */
    CHECK_INT(mission_state, MISSION_NONE);
    CHECK_INT(draws, 0);
    mission_state = MISSION_RUNNING;
    mission_time = mission_limit = 600;
    items_taken[1] = 4;
    touch(TRUE);
    CHECK_INT(mission_state, MISSION_RUNNING);
    CHECK_INT(shown, 0);
    CHECK_INT(item->mode, ITEM_WAIT);
    items_taken[3] = 0x80000000;
    touch(FALSE);
    touch(TRUE);
    CHECK_INT(mission_state, MISSION_CLEARED);
    CHECK_INT(hud_steps, 0x100);
    CHECK_INT(shown, 1);
    CHECK_PTR(shown_page, messages[5]);
    CHECK_INT(clears, 1);
    CHECK_INT(mails, 1);
    CHECK_INT(mail_mission, 77);
    CHECK_INT(mail_time, 600);
    CHECK_INT(item->mode, ITEM_TAKEN);
    CHECK_INT(item->timer, 60);
}

TEST(a_goal_too_late)
{
    item_setup(ITEM_GOAL | ITEM_MESSAGE, 0);
    mission_state = MISSION_RUNNING;
    mission_time = 601;
    mission_limit = 600;
    touch(TRUE);
    CHECK_INT(mission_state, MISSION_CLEARED);
    CHECK_INT(clears, 0);
    CHECK_INT(mails, 0);
    CHECK_PTR(shown_page, messages[MESSAGE_TOO_SLOW]);
}

TEST(a_counted_item)
{
    static const int numbers[] = {0, 31, 32, 127};
    int i;

    for (i = 0; i < 4; i++) {
        struct item_work *item =
            item_setup(ITEM_COUNTED | ITEM_MESSAGE, numbers[i]);

        items_needed = 2;
        touch(TRUE); /* no mission */
        CHECK_INT(items_taken[numbers[i] / 32], 0);
        mission_state = MISSION_RUNNING;
        touch(TRUE);
        CHECK_INT(items_taken[numbers[i] / 32], (int)(1U << (numbers[i] % 32)));
        CHECK_INT(hud_steps, 0x100);
        CHECK_PTR(shown_page, messages[5]);
        CHECK_INT(item->mode, ITEM_TAKEN);
        CHECK_INT(item->timer, 60);
        CHECK_INT(rings_added, 0);
        /* taken, it's out of play once it waits */
        item->mode = ITEM_WAIT;
        shown = 0;
        touch(FALSE);
        touch(TRUE);
        CHECK_INT(shown, 0);
        /* the last one says so */
        items_taken[numbers[i] / 32] = 0;
        items_needed = 1;
        item->touched = 0;
        touch(TRUE);
        CHECK_PTR(shown_page, messages[MESSAGE_ALL_TAKEN]);
    }
}

TEST(a_counted_item_costs_rings)
{
    struct item_work *item =
        item_setup(ITEM_COUNTED | ITEM_MESSAGE, NUMBER_COSTS_RINGS | 33);

    items_needed = 9;
    mission_state = MISSION_RUNNING;
    rings_held = 49;
    touch(TRUE);
    CHECK_INT(items_taken[1], 0);
    CHECK_INT(item->mode, ITEM_WAIT);
    CHECK_INT(shown, 1);
    CHECK_PTR(shown_page, messages[MESSAGE_NO_RINGS]);
    CHECK_INT(rings_added, 0);
    touch(FALSE);
    rings_held = 50;
    touch(TRUE);
    CHECK_INT(items_taken[1], 2);
    CHECK_INT(rings_added, -50);
    CHECK_PTR(shown_page, messages[5]);
}

TEST(what_is_in_play)
{
    static const enum mission_state states[] = {MISSION_NONE, MISSION_RUNNING,
                                                MISSION_CLEARED};
    int i;

    for (i = 0; i < 3; i++) {
        item_setup(0, 33);
        mission_state = states[i];
        CHECK_INT(download_item_in_play(&tasks[0]), TRUE);
        works[0].kind = ITEM_START;
        CHECK_INT(download_item_in_play(&tasks[0]), i == 0);
        works[0].kind = ITEM_GOAL;
        CHECK_INT(download_item_in_play(&tasks[0]), i == 1);
        works[0].kind = ITEM_COUNTED;
        CHECK_INT(download_item_in_play(&tasks[0]), i == 1);
        items_taken[1] = 2;
        CHECK_INT(download_item_in_play(&tasks[0]), FALSE);
        items_taken[1] = ~2;
        works[0].info.number |= NUMBER_COSTS_RINGS;
        CHECK_INT(download_item_in_play(&tasks[0]), i == 1);
    }
}

/* the draw */

TEST(an_item_draws)
{
    struct item_work *item = item_setup(0, 0);

    sign_material.attr_texId = 77;
    file_material.attr_texId = 78;
    item->texture = 0x05;
    item->pos.x = 10.0F;
    item->pos.y = 20.0F;
    item->pos.z = 30.0F;
    item->scl.x = 2.0F;
    item->scl.y = 3.0F;
    item->scl.z = 4.0F;
    alpha_now = 9.0F;
    njPushMatrix(NULL);
    download_item_draw(&tasks[0]);
    CHECK_INT(_stack_size_, 2);
    njPopMatrix(1);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn, &square_object);
    CHECK_PTR(drawn_texlist, &bank_a_texlist);
    CHECK_INT(drawn_texture, 5);
    CHECK_FLOAT(drawn_alpha, 9.0F); /* as it was */
    CHECK_FLOAT(alpha_now, 0.0F);
    CHECK_INT(sign_material.attr_texId, 77);
    check_point(&drawn_at, 10.0F, 20.0F, 30.0F);
    check_point(&drawn_tip, 12.0F, 26.0F, 42.0F);
    CHECK_INT(_stack_size_, 1);
    /* x, then y, then z */
    item->scl.x = item->scl.y = item->scl.z = 1.0F;
    item->ang.x = 0x4000;
    item->ang.y = 0x4000;
    item->ang.z = 0x4000;
    download_item_draw(&tasks[0]);
    check_point(&drawn_tip, 13.0F, 22.0F, 29.0F);
    item->model = MODEL_NARROW;
    download_item_draw(&tasks[0]);
    CHECK_PTR(drawn, &narrow_object);
    /* the second bank */
    draws = 0;
    item->texture = 0x1f;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 0);
    banks_loaded[1] = TRUE;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn_texlist, &bank_b_texlist);
    CHECK_INT(drawn_texture, 15);
    item->texture = 0x2f; /* no such bank: the port draws none */
    download_item_draw(&tasks[0]);
    item->texture = 0;
    banks_loaded[0] = FALSE;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 1);
}

TEST(the_files_models_draw_once_loaded)
{
    struct item_work *item = item_setup(0, 0);
    static NJS_OBJECT b;

    b.model = &file_model;
    file_model_a = &file_object;
    file_model_b = &b;
    item->model = MODEL_FILE_A;
    download_item_draw(&tasks[0]);
    item->model = MODEL_FILE_B;
    download_item_draw(&tasks[0]);
    item->model = 2;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 0);
    models_loaded[0] = TRUE;
    download_item_draw(&tasks[0]);
    item->model = MODEL_FILE_B;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 0);
    item->model = MODEL_FILE_A;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn, &file_object);
    models_loaded[0] = FALSE;
    models_loaded[1] = TRUE;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 1);
    item->model = MODEL_FILE_B;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn, &b);
}

TEST(when_an_item_draws)
{
    struct item_work *item = item_setup(0, 0);

    in_view = FALSE;
    download_item_draw(&tasks[0]);
    in_view = TRUE;
    item->mode = ITEM_GONE;
    download_item_draw(&tasks[0]);
    item->mode = ITEM_WAIT;
    item->kind = ITEM_DUG;
    download_item_draw(&tasks[0]);
    item->kind = ITEM_GOAL;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 0);
    item->mode = ITEM_TAKEN; /* out of play, but still going */
    item->timer = 61;
    alpha_now = 9.0F;
    download_item_draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn_alpha, 9.0F);
    item->timer = 60;
    alpha_now = 9.0F;
    download_item_draw(&tasks[0]);
    CHECK_FLOAT(drawn_alpha, 0.0F);
    item->timer = 15;
    download_item_draw(&tasks[0]);
    CHECK_NEAR(drawn_alpha, -0.75F, 0.001F);
    item->timer = 0;
    download_item_draw(&tasks[0]);
    CHECK_NEAR(drawn_alpha, -1.0F, 0.001F);
}

/* the collision */

TEST(a_solid_item)
{
    struct item_work *item = item_setup(ITEM_SOLID, 0);

    item->pos.x = 10.0F;
    item->pos.y = 20.0F;
    item->pos.z = 30.0F;
    item->scl.y = 2.0F;
    item->scl.z = 3.0F;
    item->ang.x = 1;
    item->ang.y = 0x4000;
    item->ang.z = 3;
    touch(FALSE);
    CHECK_INT(world_adds, 1);
    CHECK_PTR(item->object, &world_object);
    CHECK_INT(world_object.evalflags, NJD_EVAL_BREAK);
    CHECK_FLOAT(world_object.scl[0], 1.0F);
    CHECK_FLOAT(world_object.scl[1], 2.0F);
    CHECK_FLOAT(world_object.scl[2], 3.0F);
    CHECK_INT(world_object.ang[0], 1);
    CHECK_INT(world_object.ang[1], 0x4000);
    CHECK_INT(world_object.ang[2], 3);
    CHECK_FLOAT(world_object.pos[0], 10.0F);
    CHECK_FLOAT(world_object.pos[1], 20.0F);
    CHECK_FLOAT(world_object.pos[2], 30.0F);
    CHECK_PTR(world_object.model, &sign_model);
    CHECK_PTR(world_object.child, NULL);
    CHECK_PTR(world_object.sibling, NULL);
    sign_model.center.x = 1.0F;
    sign_model.center.y = 2.0F;
    sign_model.center.z = 5.0F;
    sign_model.r = 7.0F;
    item->ang.x = item->ang.z = 0;
    item->flags = 0;
    touch(TRUE);
    CHECK_INT(world_adds, 1);
    CHECK_INT(item->flags, WORLD_TESTED);
    CHECK_FLOAT(range_radius, 27.0F);
    check_point(&range_at, 15.0F, 22.0F, 29.0F);
    item->flags = -1;
    touch(FALSE);
    CHECK_INT(item->flags, (Sint16)~WORLD_TESTED);
    item->ang.x = 0x4000;
    njPushMatrix(NULL);
    touch(FALSE);
    CHECK_INT(_stack_size_, 2);
    njPopMatrix(1);
    check_point(&range_at, 12.0F, 15.0F, 29.0F);
    item->ang.x = 0;
    item->ang.z = 0x4000;
    touch(FALSE);
    check_point(&range_at, 8.0F, 25.0F, 29.0F);
    tasks[0].destructor(&tasks[0]);
    CHECK_INT(world_removes, 1);
    CHECK_INT(world_frees, 1);
    CHECK_PTR(item->object, NULL);
    tasks[0].destructor(&tasks[0]);
    CHECK_INT(world_removes, 1);
}

TEST(what_a_solid_item_stands_on)
{
    struct item_work *item = item_setup(0, 0);

    file_model_a = file_model_b = &file_object;
    item->model = MODEL_FILE_A;
    download_item_collide(&tasks[0]);
    item->model = MODEL_FILE_B;
    download_item_collide(&tasks[0]);
    models_loaded[1] = TRUE;
    item->model = MODEL_FILE_A;
    download_item_collide(&tasks[0]);
    models_loaded[0] = TRUE;
    models_loaded[1] = FALSE;
    item->model = MODEL_FILE_B;
    download_item_collide(&tasks[0]);
    CHECK_INT(world_adds, 0);
    item->model = 5;
    models_loaded[0] = models_loaded[1] = TRUE;
    download_item_collide(&tasks[0]);
    file_model_a = NULL;
    item->model = MODEL_FILE_A;
    download_item_collide(&tasks[0]);
    CHECK_INT(world_adds, 0);
    file_model_a = &file_object;
    download_item_collide(&tasks[0]);
    CHECK_PTR(world_object.model, &file_model);
    item->object = NULL;
    item->model = MODEL_FILE_B;
    download_item_collide(&tasks[0]);
    CHECK_INT(world_adds, 2);
    item->object = NULL;
    item->model = MODEL_NARROW;
    download_item_collide(&tasks[0]);
    CHECK_PTR(world_object.model, &sign_model);
}

/* the clear's message, 180 steps on */

static void clear_setup(void)
{
    item_setup(0, 0);
    mission_state = MISSION_CLEARED;
    task_create(TASK_WORK, 3, mission_clear_step);
}

TEST(a_clear_shows_its_message)
{
    int i;

    clear_setup();
    for (i = 0; i < 180; i++) {
        mission_clear_step(&clear_task);
    }
    CHECK_INT(shown, 0);
    CHECK_INT(clear_kills, 0);
    mission_clear_step(&clear_task);
    CHECK_INT(shown, 1);
    CHECK_PTR(shown_page, messages[MESSAGE_CLEARED]);
    CHECK_INT(clear_kills, 1);
#ifdef SA_US
    download_number = 500;
    us_language_8c754bfc = 1;
    clear_work.timer = 1;
    mission_clear_step(&clear_task);
    CHECK_PTR(shown_page, messages[17]);
    CHECK_INT(shown_language, 1);
    download_number = 499;
    clear_work.timer = 1;
    mission_clear_step(&clear_task);
    CHECK_PTR(shown_page, messages[1]);
    CHECK_INT(shown_language, 0);
#endif
}

/* the game's own bug: it goes by message 0's flag */
TEST(a_clears_message_goes_by_the_first)
{
    clear_setup();
    mission_clear_step(&clear_task);
    messages_loaded[0] = FALSE;
    clear_work.timer = 1;
    mission_clear_step(&clear_task);
    CHECK_INT(shown, 0);
    CHECK_INT(clear_kills, 1);
    messages_loaded[0] = TRUE;
    messages_loaded[1] = FALSE;
    clear_work.timer = 1;
    mission_clear_step(&clear_task);
    CHECK_INT(shown, 1);
}

TEST(a_retry_ends_the_clear)
{
    clear_setup();
    mission_clear_step(&clear_task);
    mission_state = MISSION_NONE;
    clear_work.timer = 1;
    mission_clear_step(&clear_task);
    CHECK_INT(clear_kills, 1);
    CHECK_INT(shown, 0);
}
