/* modules/summary/staff_roll.c: the credits' lines and how they scroll, the
 * stills behind them, the last picture, and the emblem and the save after */
#include "check.h"

#include <ninja.h>
#include <stdlib.h>
#include <string.h>
/* calls that write the hardware's registers */
#define njReleaseTexture release
#define njReleaseTextureAll release_all
#define njFogDisable fog_off
static Sint32 release(NJS_TEXLIST *texlist);
static void release_all(void);
static void fog_off(void);

#include "summary/staff_roll.c"

#define POOL 600

struct advertise_font staffroll_font;
NJS_TEXLIST con_regular_texlist;
Bool draw_off;

/* the tasks, in the order they were made */
static struct task pool[POOL];
static struct task *parents[POOL];
static int levels[POOL];
static Bool dead[POOL];
static int made, killed;
static Bool no_tasks, playing;

static char *pvms[8];
static NJS_TEXLIST *pvm_lists[8], *released[16];
static int loads, releases, release_alls, fonts, resets, streams, destroyed;
static int story, story_asked, music, emblems, counts, writes, stepped, drawn;
static Bool have_emblem, quit, off_as_released;
static const char *text;
static int texts, underlines, quads, parts, covers, quad;
static Float text_x, text_y, quad_x, quad_y, quad_z, quad_scale;
static NJS_POLYGON_VTX line_box[4];
static NJS_TEXTURE_VTX cover[4];
static NJS_TEXLIST *texture, *shown_list;
static Uint32 quad_color;
static struct task emblem_task;

/* ---- the game's calls ---------------------------------------------------- */

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &pool[made];

    (void)flags;
    if (no_tasks) {
        return NULL;
    }
    CHECK(made < POOL);
    levels[made++] = level;
    task->step = step;
    return task;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, -1, step);

    if (task) {
        parents[task - pool] = parent;
        parent->child = task;
    }
    return task;
}

void task_kill(struct task *task)
{
    CHECK(!dead[task - pool]);
    dead[task - pool] = TRUE;
    killed++;
}

void task_step_children(struct task *task)
{
    int i;

    task->child = NULL;
    for (i = 0; i < made; i++) {
        if (parents[i] == task && !dead[i]) {
            pool[i].step(&pool[i]);
            if (!dead[i]) {
                task->child = &pool[i];
            }
        }
    }
}

void task_step_all(void)
{
    int i;

    stepped++;
    for (i = 0; playing && i < made; i++) {
        if (!parents[i] && !dead[i]) {
            pool[i].step(&pool[i]);
        }
    }
}

void task_draw_all(void)
{
    drawn++;
}

void task_destroy_all(void)
{
    destroyed++;
}

void task_init(void)
{
}

void heap_init(void)
{
}

void *heap_calloc(int count, int size)
{
    return calloc((size_t)count, (size_t)size);
}

static Sint32 release(NJS_TEXLIST *texlist)
{
    CHECK(releases < 16);
    released[releases++] = texlist;
    off_as_released = draw_off;
    return 1;
}

static void release_all(void)
{
    release_alls++;
}

static void fog_off(void)
{
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK(loads < 8);
    pvms[loads] = name;
    pvm_lists[loads++] = texlist;
}

void advertise_font_load(struct advertise_font *font)
{
    CHECK_PTR(font, &staffroll_font);
    fonts++;
}

void advertise_font_release(struct advertise_font *font)
{
    CHECK_PTR(font, &staffroll_font);
    fonts--;
}

/* ten a letter */
int advertise_font_string_width(const char *string)
{
    return 10 * (int)strlen(string);
}

void advertise_font_draw_string(const char *string, Float x, Float y, Float z)
{
    CHECK_FLOAT(z, 1000.0F);
    text = string;
    text_x = x;
    text_y = y;
    texts++;
}

void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans)
{
    CHECK_INT(count, 4);
    CHECK_INT(trans, 0);
    memcpy(line_box, polygon, sizeof line_box);
    underlines++;
}

void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag)
{
    CHECK_INT(count, 4);
    CHECK_INT(tex, 77);
    CHECK_INT(flag, 0);
    memcpy(cover, polygon, sizeof cover);
    covers++;
}

Uint32 screen_texture_index(NJS_TEXLIST *texlist, int number)
{
    CHECK_INT(number, 0);
    return 77;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture = texlist;
    return 1;
}

/* a logo is 100 by 40 */
void screen_texture_size(NJS_TEXLIST *texlist, int number, Uint32 *width,
                         Uint32 *height)
{
    CHECK_PTR(texlist, &staff_roll_logo_texlist);
    CHECK(number >= 0 && number < 4);
    if (width) {
        *width = 100;
    }
    *height = 40;
}

Uint32 color_from_argb_unit(NJS_ARGB *argb)
{
    CHECK_FLOAT(argb->r, 1.0F);
    CHECK_FLOAT(argb->g, 1.0F);
    CHECK_FLOAT(argb->b, 1.0F);
    return (Uint32)(argb->a * 100.0F);
}

void screen_quad_color(Uint32 color)
{
    quad_color = color;
}

void screen_quad_draw_scaled(int number, Float x, Float y, Float z,
                             Float scale_x, Float scale_y)
{
    CHECK_FLOAT(scale_x, scale_y);
    quad = number;
    quad_x = x;
    quad_y = y;
    quad_z = z;
    quad_scale = scale_x;
    shown_list = texture;
    quads++;
}

void screen_parts_draw(const struct screen_parts *picture, Float x, Float y,
                       Float z)
{
    CHECK_PTR(picture, &staff_roll_last_parts);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 0.0F);
    CHECK_FLOAT(z, 20000.0F);
    shown_list = texture;
    parts++;
}

int get_character(void)
{
    return 5;
}

int menu_get_story(int character)
{
    story_asked = character;
    return story;
}

void stream_request_music(int number)
{
    music = number;
}

void stream_reset(void)
{
    resets++;
}

void stream_destroy(void)
{
    streams++;
}

Bool emblem_check_story(struct save *save, int character)
{
    CHECK_PTR(save, &saves[save_slot]);
    CHECK_INT(character, staff_roll_characters[story]);
    return have_emblem;
}

void emblem_set_story(struct save *save, int character)
{
    CHECK_PTR(save, &saves[save_slot]);
    CHECK_INT(character, staff_roll_characters[story]);
    emblems++;
}

struct task *emblem_start_count_display(void)
{
    counts++;
    return &emblem_task;
}

int save_write(void)
{
    writes++;
    return 0;
}

Bool pad_quit_pressed(int unused)
{
    CHECK_INT(unused, 0);
    return quit;
}

static void begin(void)
{
    memset(pool, 0, sizeof pool);
    memset(parents, 0, sizeof parents);
    memset(dead, 0, sizeof dead);
    made = killed = 0;
    no_tasks = playing = FALSE;
    loads = releases = release_alls = fonts = resets = streams = 0;
    destroyed = story = emblems = counts = writes = stepped = drawn = 0;
    music = story_asked = -1;
    have_emblem = quit = off_as_released = draw_off = FALSE;
    texts = underlines = quads = parts = covers = 0;
    save_slot = 1;
}

/* ---- the roll's modes ---------------------------------------------------- */

TEST(a_roll_starts_with_the_storys_stills)
{
    static char *const last[STORIES] = {
        "endbg_last_sonic",     "endbg_last_tails", "endbg_last_knuckles",
        "endbg_last_amy",       "endbg_last_big",   "endbg_last_e102",
        "endbg_last_supersonic"};
    int i, count;

    for (i = 0; i < STORIES; i++) {
        begin();
        story = i;
        staff_roll_stills[i].texlists[0]->nbTexture = 1;
        CHECK_INT(staff_roll_start(NULL), 1);
        CHECK_INT(story_asked, 5);
        count = i == 6 ? 4 : 3;
        CHECK_INT(loads, count + 3);
        CHECK_STR(pvms[0], "endbg_logo");
        CHECK_PTR(pvm_lists[0], &staff_roll_logo_texlist);
        CHECK_PTR(pvm_lists[1], staff_roll_stills[i].texlists[0]);
        CHECK_STR(pvms[count + 1], last[i]);
        CHECK_PTR(pvm_lists[count + 1], staff_roll_stills[i].last_texlist);
        CHECK_STR(pvms[count + 2], "con_regular");
        CHECK_INT(fonts, 1);
        CHECK_INT(resets, 1);
        CHECK_INT(made, 3);
        CHECK(pool[0].step == staff_roll_music_step);
        CHECK_INT(levels[0], 4);
        CHECK_PTR(staff_roll_credits_task, &pool[1]);
        CHECK_INT(levels[1], 1);
        CHECK_PTR(staff_roll_stills_task, &pool[2]);
        CHECK_INT(levels[2], 2);
        CHECK_INT(((struct credits *)pool[1].extra)->steps,
                  staff_roll_steps[i]);
    }
}

TEST(each_story_has_its_music)
{
    static const int tunes[STORIES] = {
        MUSIC_SONIC, MUSIC_TAILS, MUSIC_KNUCKLES, MUSIC_AMY,
        MUSIC_BIG,   MUSIC_E102,  MUSIC_MAINTHEM};
    int i;

    for (i = -1; i < STORIES; i++) {
        begin();
        story = i;
        staff_roll_music_step(&pool[0]);
        CHECK_INT(music, i < 0 ? -1 : tunes[i]);
        CHECK_INT(killed, 1);
    }
}

TEST(the_end_releases_what_the_start_loaded)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        story = 6;
        staff_roll_start(NULL);
        release_alls = streams = 0;
        staff_roll_emblem_task = i ? &emblem_task : NULL;
        staff_roll_end(NULL);
        CHECK_INT(fonts, 0);
        CHECK_INT(killed, 1);
        CHECK_PTR(staff_roll_credits_task, NULL);
        CHECK_INT(destroyed, 1);
        CHECK_INT(stepped, 1);
        CHECK_INT(streams, 1);
        CHECK_INT(release_alls, 1);
        /* the emblem count's start released the logos already */
        CHECK_INT(releases, i ? 5 : 6);
        CHECK_PTR(released[0], &supersonic_stills_0_texlist);
        CHECK_PTR(released[3], &supersonic_stills_3_texlist);
        CHECK_PTR(released[4], &supersonic_last_texlist);
        CHECK_INT(off_as_released, TRUE);
        CHECK_INT(draw_off, FALSE);
        staff_roll_end(NULL); /* without a credits task */
        CHECK_INT(killed, 1);
    }
}

/* run the roll's step, and check what it returns */
static void run(int count)
{
    while (count-- > 0) {
        CHECK_INT(staff_roll_step(NULL), OVERLAY_RUNNING);
    }
}

/* the roll as the last picture has faded out */
static void finish_pictures(void)
{
    begin();
    staff_roll_start(NULL);
    staff_roll_mode = ROLL_LAST;
    ((struct stills *)staff_roll_stills_task->extra)->done = 1;
    run(1);
    CHECK_INT(staff_roll_mode, ROLL_EMBLEM);
}

TEST(the_last_picture_follows_the_credits)
{
    struct credits *credits;
    struct stills *stills;

    begin();
    staff_roll_start(NULL);
    credits = staff_roll_credits_task->extra;
    stills = staff_roll_stills_task->extra;
    credits->done = 1;
    run(1);
    CHECK_INT(staff_roll_mode, ROLL_CREDITS);
    CHECK_INT(stepped, 1);
    CHECK_INT(drawn, 1);
    credits->done = 0;
    run(5);
    CHECK_INT(staff_roll_mode, ROLL_CREDITS);
    credits->done = 1;
    run(1);
    CHECK_INT(staff_roll_mode, ROLL_LAST);
    CHECK_INT(dead[1], TRUE);
    CHECK_PTR(staff_roll_credits_task, NULL);
    CHECK_INT(stills->mode, LAST_FADE_IN);
    CHECK_FLOAT(stills->fade_steps, 120.0F);
    run(5);
    CHECK_INT(staff_roll_mode, ROLL_LAST);
    streams = 0;
    stills->done = 1;
    run(1);
    CHECK_INT(staff_roll_mode, ROLL_EMBLEM);
    CHECK_INT(dead[2], TRUE);
    CHECK_PTR(staff_roll_stills_task, NULL);
    CHECK_INT(streams, 1);
}

TEST(without_their_tasks_the_modes_wait)
{
    begin();
    staff_roll_mode = ROLL_CREDITS;
    staff_roll_credits_task = staff_roll_stills_task = NULL;
    run(3);
    CHECK_INT(staff_roll_mode, ROLL_CREDITS);
    staff_roll_mode = ROLL_LAST;
    run(3);
    CHECK_INT(staff_roll_mode, ROLL_LAST);
}

TEST(a_new_emblem_is_counted_and_saved)
{
    int i;

    for (i = 0; i < STORIES; i++) {
        finish_pictures();
        story = i;
        run(10);
        CHECK_INT(emblems, 0);
        releases = 0;
        run(1);
        CHECK_INT(story_asked, 0);
        CHECK_INT(emblems, 1);
        CHECK_INT(counts, 1);
        CHECK_INT(releases, 1);
        CHECK_PTR(released[0], &staff_roll_logo_texlist);
        run(300);
        CHECK_INT(writes, 0);
        run(1);
        CHECK_INT(writes, 1);
        run(121);
        CHECK_INT(staff_roll_mode, ROLL_END);
        CHECK_INT(destroyed, 0);
        CHECK_INT(staff_roll_step(NULL), OVERLAY_DONE);
        CHECK_INT(destroyed, 1);
        CHECK_INT(writes, 1);
        run(3); /* and it has ended */
        CHECK_INT(destroyed, 1);
    }
}

TEST(an_emblem_held_already_ends_the_roll)
{
    finish_pictures();
    have_emblem = TRUE;
    run(11);
    CHECK_INT(staff_roll_mode, ROLL_END);
    CHECK_INT(emblems + counts, 0);
    CHECK_INT(staff_roll_step(NULL), OVERLAY_DONE);
    CHECK_INT(writes, 0);
}

TEST(quitting_ends_the_roll_at_once)
{
    begin();
    staff_roll_start(NULL);
    run(4);
    quit = TRUE;
    CHECK_INT(staff_roll_step(NULL), OVERLAY_RESET);
    CHECK_INT(destroyed, 1);
    CHECK_INT(fonts, 0);
}

/* ---- the credits --------------------------------------------------------- */

TEST(a_line_takes_a_height_by_its_kind_and_the_next)
{
    static const int heights[] = {64, 32,  40,  32,  0,  256,
                                  32, 480, 480, 200, 480};
    struct staff_line lines[2];
    struct staff_script script = {lines, 2};
    int kind;

    memset(lines, 0, sizeof lines);
    for (kind = LINE_BREAK; kind <= LINE_STILLS_END; kind++) {
        lines[0].kind = (Uint8)kind;
        lines[0].parameter = 200; /* a gap's height */
        lines[1].kind = LINE_NAME;
        CHECK_INT((int)credits_line_height(&script, 0), heights[kind]);
        lines[1].kind = LINE_BREAK;
        CHECK_INT((int)credits_line_height(&script, 0), 96);
        lines[1].kind = LINE_ROLE;
        CHECK_INT((int)credits_line_height(&script, 0),
                  heights[kind] + (kind == LINE_BLANK ? 0 : 32));
        lines[1].kind = (Uint8)kind;
        lines[1].parameter = 200;
        CHECK_INT((int)credits_line_height(&script, 1), heights[kind]);
    }
    CHECK_INT((int)credits_line_height(&script, 2), 96);
    CHECK_INT((int)credits_line_height(&script, (unsigned int)-1), 96);
}

TEST(the_stills_height_ends_past_their_end)
{
    struct staff_line lines[] = {{LINE_TITLE, 0, ""},
                                 {LINE_STILLS_END, 0, ""},
                                 {LINE_NAME, 0, ""},
                                 {LINE_CENTERED, 0, ""}};
    struct staff_script script = {lines, 4};

    CHECK_INT((int)credits_height(&script), 32 + 480 + 32);
    CHECK_INT((int)credits_stills_height(&script), 32 + 480);
    lines[1].kind = LINE_NAME;
    CHECK_INT((int)credits_stills_height(&script), 96);
    CHECK_INT((int)credits_height(&script), 96);
    script.count = 1;
    CHECK_INT((int)credits_height(&script), 0);
}

/* a roll of lines at a speed, past its first step */
static struct credits *place_credits(struct staff_script *script, Float speed)
{
    struct credits *credits;

    begin();
    CHECK_PTR(credits_create(script, 0), &pool[0]);
    credits = pool[0].extra;
    credits->speed = speed;
    pool[0].step(&pool[0]);
    CHECK_INT(credits->mode, CREDITS_SCROLL);
    return credits;
}

TEST(credits_start_32_down_at_the_storys_speed)
{
    struct credits *credits;
    int i;

    for (i = 0; i < STORIES; i++) {
        begin();
        CHECK_PTR(credits_create(&staff_roll_script, i), &pool[0]);
        credits = pool[0].extra;
        CHECK_INT(credits->next_y, 32);
        CHECK_INT(credits->story, i);
        CHECK_FLOAT(credits->margin, 16.0F);
        CHECK_NEAR(credits->speed * (Float)staff_roll_steps[i],
                   (Float)credits_height(&staff_roll_script), 0.05F);
        CHECK_FLOAT(credits->scroll, 0.0F);
    }
    begin();
    no_tasks = TRUE;
    CHECK_PTR(credits_create(&staff_roll_script, 0), NULL);
}

TEST(each_line_starts_as_the_scroll_passes_its_place)
{
    struct staff_line lines[] = {{LINE_TITLE, 0, "ABCD"},
                                 {LINE_NAME, 0, "NAME"},
                                 {LINE_CENTERED, 0, "AB"}};
    struct staff_script script = {lines, 3};
    struct credits *credits = place_credits(&script, 8.0F);
    int i;

    for (i = 0; i < 5; i++) { /* to a scroll of 40 */
        CHECK_INT(made, 1);
        pool[0].step(&pool[0]);
    }
    CHECK_INT(made, 1); /* 32 isn't past 32 */
    pool[0].step(&pool[0]);
    CHECK_INT(made, 2);
    CHECK_INT(credits->next_y, 64);
    CHECK_INT(credits->next_line, 1);
    CHECK_FLOAT(text_y, 480.0F + 32.0F - 48.0F);
    for (i = 0; i < 3; i++) {
        pool[0].step(&pool[0]);
    }
    CHECK_INT(made, 2);
    CHECK_FLOAT(credits->scroll, 72.0F);
    pool[0].step(&pool[0]);
    CHECK_INT(made, 3);
    CHECK_INT(credits->next_y, 96);
    for (i = 0; i < 4; i++) {
        pool[0].step(&pool[0]);
    }
    CHECK_INT(made, 4);
    CHECK_INT(credits->mode, CREDITS_CLEAR);
    CHECK_INT(credits->done, 0);
    /* the last line, at 96, is off the top past a scroll of 600 */
    for (i = 0; !credits->done && i < 200; i++) {
        pool[0].step(&pool[0]);
    }
    CHECK_INT(killed, 3);
    CHECK_FLOAT(credits->scroll, 608.0F);
    CHECK_INT(credits->done, 1);
}

TEST(lines_stand_by_their_kind)
{
    static const Float xs[] = {16, 300, 16, 48, 16, 320, 300, 300, 16, 16, 16};
    struct staff_line lines[1];
    struct staff_script script = {lines, 1};
    struct credits *credits;
    struct credit_line *line;
    int kind;

    for (kind = LINE_BREAK; kind <= LINE_STILLS_END; kind++) {
        lines[0].kind = (Uint8)kind;
        lines[0].parameter = 3;
        lines[0].text = "ABCD";
        credits = place_credits(&script, 1.0F);
        credits->next_y = 100;
        CHECK_PTR(credit_line_create(&pool[0]), &pool[1]);
        line = pool[1].extra;
        CHECK_FLOAT(line->x, xs[kind]);
        CHECK_FLOAT(line->y, -100.0F);
        CHECK_FLOAT(line->z, 1000.0F);
        CHECK_PTR(line->line, &lines[0]);
        pool[1].draw(&pool[1]);
        CHECK_INT(texts + quads, 0);
        credits->scroll = 200.0F;
        pool[1].step(&pool[1]);
        CHECK_INT(killed, kind == LINE_BREAK);
        CHECK_INT(texts, (kind >= LINE_TITLE && kind <= LINE_PLAIN) ||
                             kind == LINE_CENTERED || kind == LINE_CLOSING);
        CHECK_INT(underlines, kind == LINE_TITLE || kind == LINE_ROLE);
        CHECK_INT(quads, kind == LINE_LOGO);
    }
    no_tasks = TRUE;
    CHECK_PTR(credit_line_create(&pool[0]), NULL);
}

TEST(a_role_is_underlined_in_red)
{
    struct staff_line lines[] = {{LINE_ROLE, 0, "ABCDEF"}};
    struct staff_script script = {lines, 1};
    struct credits *credits = place_credits(&script, 1.0F);
    int i;

    credit_line_create(&pool[0]);
    credits->scroll = 212.0F;
    pool[1].step(&pool[1]);
    CHECK_STR(text, "ABCDEF");
    CHECK_FLOAT(text_x, 16.0F);
    CHECK_FLOAT(text_y, 300.0F);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(line_box[i].x, i < 2 ? 16.0F : 76.0F);
        CHECK_FLOAT(line_box[i].y, i % 2 ? 328.0F : 326.0F);
        CHECK_NEAR(line_box[i].z, 1.0F / 1010.0F, 1e-8F);
        CHECK_INT((int)line_box[i].col, (int)0xffff0000);
    }
}

TEST(a_line_ends_once_it_is_off_the_top)
{
    static const struct {
        int kind;
        Float height;
    } cases[] = {{LINE_NAME, 24.0F},  {LINE_LOGO, 60.0F},
                 {LINE_BLANK, 0.0F},  {LINE_GAP, 0.0F},
                 {LINE_TITLE, 24.0F}, {LINE_STILLS_END, 0.0F}};
    struct staff_line lines[1];
    struct staff_script script = {lines, 1};
    struct credits *credits;
    int i;

    for (i = 0; i < 6; i++) {
        lines[0].kind = (Uint8)cases[i].kind;
        lines[0].parameter = 3;
        lines[0].text = "A";
        credits = place_credits(&script, 1.0F);
        credit_line_create(&pool[0]);
        credits->scroll = 512.0F + cases[i].height; /* its foot is at 0 */
        pool[1].step(&pool[1]);
        CHECK_INT(killed, 0);
        credits->scroll += 0.5F;
        pool[1].step(&pool[1]);
        CHECK_INT(killed, 1);
        if (cases[i].kind == LINE_LOGO) {
            CHECK_INT(quad, 3 | QUAD_TOP);
            CHECK_FLOAT(quad_x, 320.0F);
            CHECK_FLOAT(quad_y, -60.5F);
            CHECK_FLOAT(quad_scale, 1.5F);
            CHECK_INT((int)quad_color, -1);
            CHECK_PTR(shown_list, &staff_roll_logo_texlist);
        }
    }
}

/* ---- the stills ---------------------------------------------------------- */

static struct staff_line four_lines[] = {{LINE_TITLE, 0, ""},
                                         {LINE_STILLS_END, 0, ""},
                                         {LINE_NAME, 0, ""},
                                         {LINE_NAME, 0, ""}};
static struct staff_script short_script = {four_lines, 4};

/* Sonic's stills, 2, 1 and 3 to a pvm. each has 100 steps: 10 to fade in, 80
 * to hold and 10 to fade out */
static struct stills *place_stills(void)
{
    struct stills *stills;

    begin();
    sonic_stills_0_texlist.nbTexture = 2;
    sonic_stills_1_texlist.nbTexture = 1;
    sonic_stills_2_texlist.nbTexture = 3;
    CHECK_PTR(stills_create(2, staff_roll_stills, 0, &short_script), &pool[0]);
    stills = pool[0].extra;
    stills->fade_steps = stills->full = 10.0F;
    stills->hold_steps = 80.0F;
    stills->fade_out = 90.0F;
    stills->duration = 100.0F;
    return stills;
}

static void run_stills(int count)
{
    while (count-- > 0) {
        pool[0].step(&pool[0]);
    }
}

TEST(the_stills_share_the_steps_to_their_end)
{
    struct stills *stills;

    begin();
    sonic_stills_0_texlist.nbTexture = 2;
    sonic_stills_1_texlist.nbTexture = 1;
    sonic_stills_2_texlist.nbTexture = 3;
    CHECK_INT(stills_count(&staff_roll_stills[0]), 6);
    stills_create(2, staff_roll_stills, 0, &short_script);
    stills = pool[0].extra;
    /* 15300 steps for 544 pixels, of which the stills have 512 */
    CHECK_NEAR(stills->duration, 2400.0F, 0.01F);
    CHECK_NEAR(stills->fade_steps, 240.0F, 0.01F);
    CHECK_NEAR(stills->hold_steps, 1920.0F, 0.01F);
    CHECK_FLOAT(stills->start, 0.0F);
    CHECK_NEAR(stills->full, 240.0F, 0.01F);
    CHECK_NEAR(stills->fade_out, 2160.0F, 0.01F);
    CHECK_PTR(stills->texlist, &sonic_stills_0_texlist);
    CHECK_INT(levels[0], 2);
    CHECK(pool[0].draw == stills_draw);
    begin();
    no_tasks = TRUE;
    CHECK_PTR(stills_create(2, staff_roll_stills, 0, &short_script), NULL);
}

TEST(a_still_fades_in_and_holds_and_fades_out)
{
    struct stills *stills = place_stills();
    int i;

    for (i = 0; i <= 10; i++) {
        run_stills(1);
        CHECK_NEAR(stills->colors[0].a, 0.1F * (Float)i, 1e-6F);
    }
    CHECK_INT(stills->mode, STILLS_HOLD);
    run_stills(79);
    CHECK_INT(stills->mode, STILLS_HOLD);
    CHECK_FLOAT(stills->colors[0].a, 1.0F);
    run_stills(1);
    CHECK_INT(stills->mode, STILLS_FADE_OUT);
    for (i = 9; i >= 0; i--) {
        run_stills(1);
        CHECK_NEAR(stills->colors[0].a, 0.1F * (Float)i, 1e-6F);
    }
    CHECK_INT(stills->mode, STILLS_NEXT);
    CHECK_INT(stills->texture, 0);
    run_stills(1);
    CHECK_INT(stills->mode, STILLS_FADE_IN);
    CHECK_INT(stills->texture, 1);
    CHECK_FLOAT(stills->step, 0.0F);
}

TEST(the_stills_go_through_every_pvm)
{
    static const int pvms_of[] = {0, 0, 1, 2, 2, 2};
    static const int textures[] = {0, 1, 0, 0, 1, 2};
    struct stills *stills = place_stills();
    int i;

    for (i = 0; i < 6; i++) {
        CHECK_INT(stills->pvm, pvms_of[i]);
        CHECK_INT(stills->texture, textures[i]);
        CHECK_PTR(stills->texlist, sonic_stills_texlists[pvms_of[i]]);
        CHECK_INT(stills->shown, i);
        run_stills(102); /* two more than its share */
    }
    CHECK_INT(stills->mode, STILLS_WAIT);
    CHECK_INT(stills->shown, 6);
    run_stills(500);
    CHECK_INT(stills->mode, STILLS_WAIT);
    CHECK_INT(stills->done, 0);
}

TEST(the_last_picture_takes_543_steps)
{
    struct stills *stills = place_stills();

    stills->mode = STILLS_WAIT;
    stills_show_last(&pool[0]);
    run_stills(1);
    CHECK_FLOAT(stills->colors[0].a, 0.0F);
    run_stills(60);
    CHECK_FLOAT(stills->colors[0].a, 0.5F);
    run_stills(60);
    CHECK_FLOAT(stills->colors[0].a, 1.0F);
    CHECK_INT(stills->mode, LAST_HOLD);
    run_stills(300);
    CHECK_INT(stills->mode, LAST_HOLD);
    run_stills(1);
    CHECK_INT(stills->mode, LAST_FADE_OUT);
    run_stills(61);
    CHECK_FLOAT(stills->colors[0].a, 0.5F);
    run_stills(60);
    CHECK_FLOAT(stills->colors[0].a, 0.0F);
    CHECK_INT(stills->mode, STILLS_DONE);
    CHECK_INT(stills->done, 0);
    run_stills(1);
    CHECK_INT(stills->done, 1);
    CHECK(pool[0].draw == NULL);
}

TEST(a_still_cut_short_fades_from_its_step)
{
    struct stills *stills = place_stills();

    run_stills(20);
    stills_fade_out(&pool[0], 7);
    CHECK_INT(stills->unk_06, 7);
    CHECK_INT(stills->mode, STILLS_FADE_OUT);
    run_stills(1);
    CHECK_FLOAT(stills->colors[0].a, 8.0F); /* brighter than white */
}

TEST(the_picture_draws_over_a_cover)
{
    struct stills *stills = place_stills();
    int mode, i;

    stills->texture = 1;
    stills->colors[0].a = 0.5F;
    for (mode = STILLS_START; mode <= STILLS_DONE; mode++) {
        stills->mode = (Uint8)mode;
        quads = parts = covers = 0;
        shown_list = NULL;
        stills_draw(&pool[0]);
        CHECK_INT(quads, mode >= STILLS_FADE_IN && mode <= STILLS_FADE_OUT);
        CHECK_INT(parts, mode >= LAST_FADE_IN && mode <= LAST_FADE_OUT);
        CHECK_INT(covers, 1);
        CHECK_PTR(shown_list, quads   ? &sonic_stills_0_texlist
                              : parts ? &sonic_last_texlist
                                      : NULL);
        CHECK_PTR(texture, &sonic_stills_0_texlist);
        CHECK_INT((int)quad_color, 50);
    }
    CHECK_INT(quad, 1 | QUAD_CENTERED);
    CHECK_FLOAT(quad_x, 320.0F);
    CHECK_FLOAT(quad_y, 277.5F);
    CHECK_FLOAT(quad_z, 20000.0F);
    CHECK_FLOAT(quad_scale, 1.5F);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(cover[i].x, i < 2 ? 0.0F : 640.0F);
        CHECK_FLOAT(cover[i].y, i % 2 ? 480.0F : 0.0F);
        CHECK_NEAR(cover[i].z, 1.0F / 20010.0F, 1e-9F);
        CHECK_FLOAT(cover[i].u, 1.0F);
        CHECK_FLOAT(cover[i].v, 1.0F);
        CHECK_INT((int)cover[i].col, -1);
    }
    CHECK_INT(port_wide_cover, FALSE);
}

/* ---- a whole roll -------------------------------------------------------- */

TEST(every_story_rolls_to_its_end)
{
    struct stills *stills;
    int i, j, steps, result;

    for (i = 0; i < STORIES; i++) {
        begin();
        story = i;
        playing = TRUE;
        for (j = 0; j < staff_roll_stills[i].count; j++) {
            staff_roll_stills[i].texlists[j]->nbTexture = 9;
        }
        staff_roll_start(NULL);
        stills = staff_roll_stills_task->extra;
        for (steps = 0; staff_roll_mode <= ROLL_CREDITS && steps < 30000;
             steps++) {
            run(1);
        }
        CHECK_INT(made, 3 + 414);
        CHECK_INT(stills->shown, 9 * staff_roll_stills[i].count);
        /* the lines after the first, then the closing one's way off */
        CHECK(steps > staff_roll_steps[i]);
        CHECK(steps < staff_roll_steps[i] + 1000);
        for (result = 0; !result && steps < 30000; steps++) {
            result = staff_roll_step(NULL);
        }
        CHECK_INT(result, OVERLAY_DONE);
        CHECK_INT(writes, 1);
    }
}
