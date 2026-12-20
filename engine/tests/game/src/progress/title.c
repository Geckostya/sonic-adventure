/* the title, src/progress/title.c: its start, the music's wait, the picture
 * with its timeout, start, the mail and the debug unlock, each fade between
 * screens and what it loads and releases, the cards with their wrap,
 * timeout, fading cards and the history print, the guide's two pages and
 * the press start blink, the start of a story or a recorded stage, the
 * demo, the quit, the debug menu's three columns, and the fades' levels,
 * colors and the loading screen */
#include "check.h"

#include <string.h>

#include "fakes/xmtrx.h"
#include "progress/title.c"

/* ---- what is drawn --------------------------------------------------------- */

struct sprite_draw {
    NJS_TEXLIST *tlist;
    NJS_TEXANIM *tanim;
    Int n;
    Float pri;
    Uint32 attr;
    Float sx, sy, x, y;
    Float alpha; /* the material's alpha at the draw */
    Float red;
};
static struct sprite_draw sprites[512];
static int sprite_count;
static Float material[4];
/* every draw's texlist, past the 512 kept whole */
static NJS_TEXLIST *drawn_lists[8192];

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    struct sprite_draw *d = &sprites[sprite_count & 511];

    drawn_lists[sprite_count++ & 8191] = sp->tlist;

    d->tlist = sp->tlist;
    d->tanim = sp->tanim;
    d->n = n;
    d->pri = pri;
    d->attr = attr;
    d->sx = sp->sx;
    d->sy = sp->sy;
    d->x = sp->p.x;
    d->y = sp->p.y;
    d->alpha = material[0];
    d->red = material[1];
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material[0] = alpha;
    material[1] = red;
    material[2] = green;
    material[3] = blue;
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    material[0] = mat->a;
    material[1] = mat->r;
    material[2] = mat->g;
    material[3] = mat->b;
}

static NJS_TEXLIST *set_texture;

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    set_texture = texlist;
    return 1;
}

static Uint32 quad_colors[64];
static Uint32 quad_attrs[64];
static int quads;

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 4);
    CHECK_INT(p->num, 4);
    CHECK_FLOAT(pri, -0.01F);
    CHECK_FLOAT(p->p[0].x, 0.0F);
    CHECK_FLOAT(p->p[1].x, 0.0F);
    CHECK_FLOAT(p->p[2].x, SCREEN_WIDTH);
    CHECK_FLOAT(p->p[3].x, SCREEN_WIDTH);
    CHECK_FLOAT(p->p[0].y, 0.0F);
    CHECK_FLOAT(p->p[3].y, 0.0F);
    CHECK_FLOAT(p->p[1].y, SCREEN_HEIGHT);
    CHECK_FLOAT(p->p[2].y, SCREEN_HEIGHT);
    CHECK_INT(p->col[1].color, p->col[0].color);
    CHECK_INT(p->col[2].color, p->col[0].color);
    CHECK_INT(p->col[3].color, p->col[0].color);
    CHECK_PTR(p->tex, NULL);
    quad_colors[quads & 63] = p->col[0].color;
    quad_attrs[quads++ & 63] = attr;
}

/* ---- what is printed ------------------------------------------------------- */

struct printed {
    Int loc;
    Uint32 color;
    char text[16];
    int value;
};
static struct printed prints[256];
static int print_count;
static Uint32 print_color;

void njPrintColor(Uint32 color)
{
    print_color = color;
}

void njPrintC(Int loc, const char *s)
{
    struct printed *p = &prints[print_count++ & 255];

    p->loc = loc;
    p->color = print_color;
    strncpy(p->text, s, sizeof p->text - 1);
    p->value = -1;
}

void njPrintD(Int loc, Int val, Int digit)
{
    struct printed *p = &prints[print_count++ & 255];

    CHECK_INT(digit, 5);
    p->loc = loc;
    p->color = print_color;
    p->text[0] = '\0';
    p->value = val;
}

void debug_print_stage_name(Int loc, Sint16 stage_act)
{
    struct printed *p = &prints[print_count++ & 255];

    p->loc = loc;
    p->color = print_color;
    strcpy(p->text, "@");
    p->value = (Uint16)stage_act;
}

static const struct printed *printed_at(Int loc)
{
    int i;

    for (i = print_count - 1; i >= 0; i--) {
        if (prints[i & 255].loc == loc) {
            return &prints[i & 255];
        }
    }
    return NULL;
}

/* ---- textures and sound ---------------------------------------------------- */

static char loads[32][16];
static NJS_TEXLIST *load_lists[32];
static int load_count;
static NJS_TEXLIST *releases[32];
static int release_count;

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    strncpy(loads[load_count & 31], name, 15);
    load_lists[load_count++ & 31] = texlist;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    releases[release_count++ & 31] = texlist;
    return 1;
}

static Bool released(NJS_TEXLIST *texlist)
{
    int i;

    for (i = 0; i < release_count; i++) {
        if (releases[i & 31] == texlist) {
            return TRUE;
        }
    }
    return FALSE;
}

static Bool loaded(const char *name, NJS_TEXLIST *texlist)
{
    int i;

    for (i = 0; i < load_count; i++) {
        if (strcmp(loads[i & 31], name) == 0 && load_lists[i & 31] == texlist) {
            return TRUE;
        }
    }
    return FALSE;
}

static int sounds[32];
static int sound_count;

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sounds[sound_count++ & 31] = se;
    return 0;
}

static int music = -1;
static int musics;
static int voice = -1;

void stream_request_music(int number)
{
    music = number;
    musics++;
}

void stream_request_voice(int number)
{
    voice = number;
}

static Bool isp;

Bool save_isp_found(void)
{
    return isp;
}

static Uint32 back[3];

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    back[0] = col1;
    back[1] = col2;
    back[2] = col3;
}

/* ---- tasks, characters and stages ------------------------------------------ */

static struct task tasks[4];
static struct task_work works[4];
static int task_count;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &tasks[task_count & 3];

    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 1);
    memset(task, 0, sizeof *task);
    memset(&works[task_count & 3], 0, sizeof works[0]);
    task->work = &works[task_count++ & 3];
    task->step = step;
    return task;
}

static struct task *killed;

void task_kill(struct task *task)
{
    killed = task;
}

static int characters[4];
static int character_count;

void set_character(Sint16 character)
{
    characters[character_count++ & 3] = character;
}

static int story_set_to = -1;
static int next_section = -100;

void story_set_character(int character)
{
    story_set_to = character;
}

void story_set_next_stage(int section)
{
    next_section = section;
}

static struct story_record record;
struct story_record *player_record = &record;

static int stage_set[2] = {-1, -1};

void stage_set_stage_act(Uint8 stage, Uint8 act)
{
    stage_set[0] = stage;
    stage_set[1] = act;
}

static int counted_play = -1;

void history_count_play(int character)
{
    counted_play = character;
}

static PDS_PERIPHERAL pad0;

/* ---- helpers ---------------------------------------------------------------- */

/* a title at its picture, past the music's wait */
static void title_at(Uint32 mode)
{
    per_info[0] = &pad0;
    title_debug = FALSE;
    title_mode = mode;
    title_music_wait = MUSIC_WAIT + 1;
    title_preset = -1;
    pad_choose_buttons = PDD_DGT_TA | PDD_DGT_ST;
}

static Sint16 press(Uint32 buttons)
{
    pad_press_live[0] = buttons;
    {
        Sint16 result = title_step();

        pad_press_live[0] = 0;
        return result;
    }
}

/* step until the mode leaves from, at most limit times. give the steps */
static int steps_while(Uint32 from, int limit)
{
    int n = 0;

    while (title_mode == from && n < limit) {
        title_step();
        n++;
    }
    return n;
}

static int count_sprites(NJS_TEXLIST *tlist)
{
    int count = 0;
    int i;

    for (i = 0; i < sprite_count && i < 8192; i++) {
        count += drawn_lists[i] == tlist;
    }
    return count;
}

static int count_sounds(int se)
{
    int count = 0;
    int i;

    for (i = 0; i < sound_count; i++) {
        count += sounds[i & 31] == se;
    }
    return count;
}

/* ---- the start ------------------------------------------------------------- */

TEST(setup_starts_at_the_picture_on_a_fresh_heap)
{
    static NJS_MATRIX room[4];

    njInitMatrix(room, 4, 0);
    title_debug = TRUE;
    title_mode = TITLE_RULES;
    title_press_start = &tasks[3];
    title_fade_white = 5;
    title_fade_level = 77;
    title_debug_stage = 9;
    title_choice = 4;
    title_music_wait = 3;
    title_timer = 50;
    recording_kind = RECORDING_PLAY;
    draw_off = FALSE;
    title_setup();
    CHECK_INT(title_debug, FALSE);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(title_mode, TITLE_SHOW);
    CHECK_PTR(title_press_start, NULL);
    CHECK_INT(title_fade_white, 0);
    CHECK_INT(title_fade_level, 0);
    CHECK_INT(title_debug_stage, 0);
    CHECK_INT(title_choice, 0);
    CHECK_INT(title_music_wait, 0);
    CHECK_INT(title_timer, 0);
    CHECK_INT(recording_kind, RECORDING_OFF);
    CHECK_INT(dat_8c7a97dc, 1);
    CHECK_INT(dat_8c7a97e0, 0);
    CHECK_INT(back[0], 0xff000000U);
    CHECK_INT(back[1], 0xff000000U);
    CHECK_INT(back[2], 0xff000000U);
    CHECK(loaded("TITLE", &title_texlist));
    CHECK_INT(load_count, 1);
    CHECK_INT(stub_calls("menu_begin"), 1);
    CHECK_INT(stub_calls("heap_init"), 1);
    CHECK_INT(stub_calls("task_init"), 1);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(stub_calls("frame_pacing_init"), 1);
    CHECK_INT(stub_calls("sound_load_stage"), 1);
    CHECK_INT(_stack_size_, 1);
    /* the point no code reads: moved, then turned -12683 about y */
    {
        Float s;
        Float c;

        host_sincos(-12683, &s, &c);
        CHECK_FLOAT(dat_8c7a9808.y, -10572.42F - 4582.89F);
        CHECK_FLOAT(dat_8c7a9808.x,
                    (-6613.86F * c) + (-1697.97F * s) - 1482.63F);
        CHECK_FLOAT(dat_8c7a9808.z,
                    (6613.86F * s) + (-1697.97F * c) + 5921.56F);
    }
}

TEST(the_music_waits_ten_frames_then_starts_once)
{
    int i;

    title_at(TITLE_SHOW);
    title_music_wait = 0;
    for (i = 0; i < MUSIC_WAIT; i++) {
        title_step();
        CHECK_INT(musics, 0);
    }
    title_step();
    CHECK_INT(musics, 1);
    CHECK_INT(music, MUSIC_TICAL);
    CHECK_INT(stub_calls("stream_reset"), 1);
    CHECK_INT(title_music_wait, MUSIC_WAIT + 1);
    for (i = 0; i < 20; i++) {
        title_step();
    }
    CHECK_INT(musics, 1);
    CHECK_INT(stub_calls("task_step_all"), 31);
}

/* ---- the picture ------------------------------------------------------------- */

TEST(the_picture_shows_151_frames_then_fades_to_a_demo)
{
    title_at(TITLE_SHOW);
    CHECK_INT(steps_while(TITLE_SHOW, 1000), SHOW_FRAMES + 1);
    CHECK_INT(title_mode, TITLE_SHOW_TO_DEMO);
    CHECK(loaded("LOADING", &loading_texlist));
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(stub_calls("pad_scan"), SHOW_FRAMES + 1);
    CHECK_INT(stub_calls("pad_enable"), SHOW_FRAMES + 1);
    /* each frame draws the picture's six pieces and a black fade */
    CHECK_INT(count_sprites(&title_texlist), 6 * (SHOW_FRAMES + 1));
    CHECK_INT(quads, 10);
    CHECK_INT(quad_attrs[0], NJD_FILL | NJD_TRANSPARENT);
    CHECK_INT(quad_colors[0], 0xe7U << 24);
    CHECK_INT(quad_colors[9], 0x0fU << 24);
}

TEST(the_pictures_pieces)
{
    int i;

    title_at(TITLE_SHOW);
    title_step();
    CHECK_INT(sprite_count, 6);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(sprites[i].tlist, &title_texlist);
        CHECK_PTR(sprites[i].tanim, title_texanims);
        CHECK_INT(sprites[i].n, i);
        CHECK_FLOAT(sprites[i].pri, -10.0F);
        CHECK_INT(sprites[i].attr, 0);
        CHECK_FLOAT(sprites[i].sx, 1.0F);
        CHECK_FLOAT(sprites[i].sy, 1.0F);
        CHECK_FLOAT(sprites[i].x, SCREEN_MIDDLE_X);
        CHECK_FLOAT(sprites[i].y, 0.0F);
    }
    CHECK_PTR(set_texture, &title_texlist);
}

TEST(start_goes_to_the_cards_in_white)
{
    title_at(TITLE_SHOW);
    title_fade_level = -24;
    press(PDD_DGT_ST);
    CHECK_INT(title_mode, TITLE_SHOW_TO_CARDS);
    CHECK_INT(title_fade_white, -1);
    CHECK_INT(count_sounds(SE_CHOOSE), 1);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(debug_unlocked, 0);
    /* the same frame fades in white */
    CHECK_INT(quad_colors[0], 0xffffffffU);
    CHECK_INT(quad_attrs[0], NJD_FILL);
}

TEST(start_with_x_unlocks_debug)
{
    title_at(TITLE_SHOW);
    pad_held_live[0] = PDD_DGT_TX;
    press(PDD_DGT_ST);
    CHECK_INT(debug_unlocked, 1);
    CHECK_INT(title_mode, TITLE_SHOW_TO_CARDS);
}

TEST(start_with_a_preset_goes_to_its_guide)
{
    static const int presets[] = {0, 3, 5};
    int i;

    for (i = 0; i < 3; i++) {
        title_at(TITLE_SHOW);
        title_preset = presets[i];
        title_choice = 1;
        press(PDD_DGT_ST);
        CHECK_INT(title_mode, TITLE_SHOW_TO_GUIDE);
        CHECK_INT(title_choice, presets[i]);
    }
}

TEST(a_and_start_writes_the_mail_and_leaves)
{
    title_at(TITLE_SHOW);
    isp = TRUE;
    pad_held_live[0] = PDD_DGT_TA;
    press(PDD_DGT_ST);
    CHECK_INT(voice, VOICE_LEAVING);
    CHECK_INT(stub_calls("save_write_player_mail"), 1);
#ifdef NONMATCHING
    CHECK(stub_calls("save_write_chao_mail") <= 0);
#endif
    CHECK_INT(stub_calls("game_leave"), 1);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(title_mode, TITLE_SHOW);
    CHECK_INT(title_fade_white, 0);
    CHECK_INT(sound_count, 0);
}

TEST(a_and_start_without_settings_says_so)
{
    title_at(TITLE_SHOW);
    isp = FALSE;
    pad_held_live[0] = PDD_DGT_TA | PDD_DGT_TX;
    press(PDD_DGT_ST);
    CHECK_INT(voice, VOICE_NO_SETTINGS);
    CHECK_INT(stub_calls("game_leave"), 0);
    CHECK_INT(stub_calls("save_write_player_mail"), 0);
    CHECK_INT(title_mode, TITLE_SHOW);
    CHECK_INT(debug_unlocked, 0);
}

TEST(a_held_without_start_does_nothing)
{
    title_at(TITLE_SHOW);
    isp = TRUE;
    pad_held_live[0] = PDD_DGT_TA;
    press(PDD_DGT_TB);
    CHECK_INT(voice, -1);
    CHECK_INT(title_mode, TITLE_SHOW);
}

TEST(x_and_y_held_quit_to_the_stage_select)
{
    title_at(TITLE_SHOW);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    CHECK_INT(title_step(), 0);
    CHECK_INT(title_mode, TITLE_QUIT);
    CHECK_INT(debug_unlocked, 1);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(title_step(), TITLE_STAGE_SELECT);
    CHECK_INT(title_mode, TITLE_DONE);
    CHECK(released(&title_texlist));
    CHECK(released(&c_select1_texlist));
    CHECK(released(&c_select2_texlist));
    CHECK_INT(release_count, 3);
}

TEST(x_or_y_alone_stays)
{
    static const Uint32 held[] = {PDD_DGT_TX, PDD_DGT_TY, PDD_DGT_TA};
    int i;

    for (i = 0; i < 3; i++) {
        title_at(TITLE_SHOW);
        pad_held_live[0] = held[i];
        title_step();
        CHECK_INT(title_mode, TITLE_SHOW);
    }
    CHECK_INT(debug_unlocked, 0);
}

/* ---- the fades between screens ------------------------------------------------ */

TEST(the_fade_to_a_demo_then_the_demo)
{
    title_at(TITLE_SHOW_TO_DEMO);
    title_fade_level = 255;
    /* 255 down by 24 to -33 in 12 steps, then one more past -30 */
    CHECK_INT(steps_while(TITLE_SHOW_TO_DEMO, 100), 13);
    CHECK_INT(title_mode, TITLE_DEMO);
    CHECK_INT(title_fade_level, 0);
    CHECK_INT(count_sprites(&title_texlist), 6 * 13);
    CHECK(count_sprites(&loading_texlist) > 0);
    CHECK_INT(title_step(), TITLE_PLAY);
    CHECK_INT(title_mode, TITLE_DONE);
    CHECK(released(&title_texlist));
    CHECK_INT(release_count, 1);
    CHECK_INT(stub_calls("demo_advance"), 1);
    CHECK_INT(stub_calls("task_destroy_all"), 1);
    CHECK_INT(stub_calls("stream_destroy"), 1);
}

TEST(a_step_after_the_end_quits)
{
    title_at(TITLE_DONE);
    CHECK_INT(title_step(), 0);
    CHECK_INT(title_mode, TITLE_QUIT);
    title_at(18);
    CHECK_INT(title_step(), 0);
    CHECK_INT(title_mode, TITLE_QUIT);
    title_at(0xffffffffU);
    title_step();
    CHECK_INT(title_mode, TITLE_QUIT);
}

TEST(the_fade_to_the_cards_loads_them)
{
    title_at(TITLE_SHOW_TO_CARDS);
    title_timer = 77;
    CHECK_INT(steps_while(TITLE_SHOW_TO_CARDS, 100), 3);
    CHECK_INT(title_mode, TITLE_CARDS);
    CHECK_INT(title_timer, 0);
    CHECK(released(&title_texlist));
    CHECK(loaded("C_SELECT1", &c_select1_texlist));
    CHECK(loaded("C_SELECT2", &c_select2_texlist));
    CHECK_INT(music, MUSIC_CHARACTR);
    CHECK_INT(stub_calls("stream_reset"), 1);
    CHECK_INT(count_sprites(&title_texlist), 18);
    CHECK_INT(quads, 3);
    CHECK_INT(quad_colors[0], 0xffffffffU);
}

TEST(the_cards_time_out_back_to_the_picture)
{
    title_at(TITLE_CARDS);
    title_fade_level = 255;
    CHECK_INT(steps_while(TITLE_CARDS, 1000), CARDS_FRAMES + 1);
    CHECK_INT(title_mode, TITLE_CARDS_TO_SHOW);
    title_timer = 9;
    CHECK_INT(steps_while(TITLE_CARDS_TO_SHOW, 100), 14);
    CHECK_INT(title_mode, TITLE_SHOW);
    CHECK_INT(title_timer, 0);
    CHECK(released(&c_select1_texlist));
    CHECK(released(&c_select2_texlist));
    CHECK(loaded("TITLE", &title_texlist));
}

TEST(each_choice_fades_to_its_guide_with_its_music)
{
    static const struct {
        const char *file;
        NJS_TEXLIST *texlist;
        int music;
    } guides[CHOICES] = {
        {"TGS_SOUSA_S", &tgs_sousa_s_texlist, MUSIC_ADVSONIC},
        {"TGS_SOUSA_T", &tgs_sousa_t_texlist, MUSIC_ADVMILES},
        {"TGS_SOUSA_A", &tgs_sousa_a_texlist, MUSIC_ADVAMY},
        {"TGS_SOUSA_E", &tgs_sousa_e_texlist, MUSIC_ADVE102},
        {"TGS_SOUSA_B", &tgs_sousa_b_texlist, MUSIC_ADVBIG},
        {"TGS_SOUSA_K", &tgs_sousa_k_texlist, MUSIC_ADVKNKLS},
    };
    int i;

    for (i = 0; i < CHOICES; i++) {
        title_at(TITLE_CARDS_TO_GUIDE);
        title_choice = (Sint8)i;
        title_fade_level = -40;
        title_step();
        CHECK_INT(title_mode, TITLE_CONTROLS);
        CHECK_INT(title_timer, PAGE_FRAMES);
        CHECK(loaded(guides[i].file, guides[i].texlist));
        CHECK(loaded("PRESSSTART", &press_start_texlist));
        CHECK_INT(music, guides[i].music);
        CHECK_PTR(title_press_start, &tasks[i & 3]);
        CHECK(title_press_start->step == title_press_start_step);
        CHECK(title_press_start->destructor == title_press_start_destroy);
    }
    CHECK(released(&c_select1_texlist));
    CHECK(released(&c_select2_texlist));
}

TEST(the_fade_to_a_preset_guide_skips_the_music)
{
    title_at(TITLE_SHOW_TO_GUIDE);
    title_choice = CHOICE_BIG;
    title_fade_level = -40;
    title_step();
    CHECK_INT(title_mode, TITLE_CONTROLS);
    CHECK_INT(title_timer, PAGE_FRAMES);
    CHECK(released(&title_texlist));
    CHECK(loaded("TGS_SOUSA_B", &tgs_sousa_b_texlist));
    CHECK(loaded("PRESSSTART", &press_start_texlist));
    CHECK_INT(musics, 0);
    CHECK_PTR(title_press_start, &tasks[0]);
    CHECK(tasks[0].destructor == title_press_start_destroy);
}

TEST(a_fade_in_progress_changes_nothing)
{
    static const Uint32 modes[] = {
        TITLE_SHOW_TO_DEMO, TITLE_SHOW_TO_CARDS,    TITLE_CARDS_TO_SHOW,
        TITLE_CARDS_TO_GUIDE, TITLE_CONTROLS_TO_RULES, TITLE_SHOW_TO_GUIDE,
        TITLE_RULES_TO_START};
    int i;

    for (i = 0; i < 7; i++) {
        title_at(modes[i]);
        title_fade_level = -30;
        title_step();
        CHECK_INT(title_mode, modes[i]);
        CHECK_INT(title_fade_level, -54);
    }
    CHECK_INT(load_count, 0);
    CHECK_INT(release_count, 0);
}

TEST(the_controls_fade_to_the_rules)
{
    int i;

    title_at(TITLE_CONTROLS_TO_RULES);
    title_choice = CHOICE_E102;
    title_timer = 3;
    title_fade_level = -40;
    title_step();
    CHECK_INT(title_mode, TITLE_RULES);
    CHECK_INT(title_timer, PAGE_FRAMES);
    CHECK_INT(sprite_count, 6);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(sprites[i].tlist, &tgs_sousa_e_texlist);
        CHECK_PTR(sprites[i].tanim, title_controls_texanims);
        CHECK_INT(sprites[i].n, i);
        CHECK_FLOAT(sprites[i].pri, -10.0F);
        CHECK_FLOAT(sprites[i].x, SCREEN_MIDDLE_X);
    }
}

TEST(the_rules_fade_to_the_start)
{
    int i;

    title_at(TITLE_RULES_TO_START);
    title_choice = CHOICE_AMY;
    title_press_start = &tasks[2];
    title_fade_level = -40;
    title_step();
    CHECK_INT(title_mode, TITLE_START);
    CHECK_PTR(killed, &tasks[2]);
    CHECK(released(&tgs_sousa_a_texlist));
    for (i = 0; i < 6; i++) {
        CHECK_PTR(sprites[i].tanim, title_rules_texanims);
        CHECK_PTR(sprites[i].tlist, &tgs_sousa_a_texlist);
    }
    /* the loading screen at the fade's level: 0 is opaque */
    CHECK_INT(sprite_count, 12);
    CHECK_FLOAT(sprites[6].alpha, 1.0F);
    /* without the task there is nothing to kill */
    title_at(TITLE_RULES_TO_START);
    title_press_start = NULL;
    killed = NULL;
    title_fade_level = -40;
    title_step();
    CHECK_PTR(killed, NULL);
}

/* ---- the cards --------------------------------------------------------------- */

TEST(the_cards_fade_in_from_white)
{
    title_at(TITLE_CARDS);
    title_fade_level = 0;
    title_step();
    CHECK_INT(title_fade_level, 24);
    CHECK_INT(quad_colors[0], 0xe7ffffffU);
    CHECK_INT(quad_attrs[0], NJD_FILL | NJD_TRANSPARENT);
    title_fade_level = 300;
    title_step();
    CHECK_INT(title_fade_level, 255);
    CHECK_INT(quads, 1);
}

TEST(left_and_right_move_the_choice_and_wrap)
{
    static const struct {
        int from;
        Uint32 buttons;
        int to;
    } moves[] = {
        {0, PDD_DGT_KR, 1},         {0, PDD_DGT_TR, 1},
        {4, PDD_DGT_KR, 5},         {5, PDD_DGT_KR, 0},
        {5, PDD_DGT_TR, 0},         {1, PDD_DGT_KL, 0},
        {1, PDD_DGT_TL, 0},         {0, PDD_DGT_KL, 5},
        {0, PDD_DGT_TL, 5},         {3, PDD_DGT_KL | PDD_DGT_KR, 4},
        {3, PDD_DGT_KU | PDD_DGT_KD, 3},
    };
    int i;

    for (i = 0; i < 11; i++) {
        title_at(TITLE_CARDS);
        title_choice = (Sint8)moves[i].from;
        title_timer = 400;
        sound_count = 0;
        press(moves[i].buttons);
        CHECK_INT(title_choice, moves[i].to);
        CHECK_INT(title_mode, TITLE_CARDS);
        if (moves[i].from == moves[i].to) {
            CHECK_INT(title_timer, 401);
            CHECK_INT(sound_count, 0);
        } else {
            CHECK_INT(title_timer, 0);
            CHECK_INT(count_sounds(SE_MOVE),
                      moves[i].buttons == (PDD_DGT_KL | PDD_DGT_KR) ? 2 : 1);
        }
    }
}

TEST(a_move_restarts_the_cards_timeout)
{
    title_at(TITLE_CARDS);
    title_timer = CARDS_FRAMES;
    press(PDD_DGT_KR);
    CHECK_INT(title_mode, TITLE_CARDS_TO_SHOW);
    CHECK_INT(title_timer, 0);
}

TEST(choosing_a_card)
{
    static const Uint32 chooses[] = {PDD_DGT_TA, PDD_DGT_ST};
    int i;

    for (i = 0; i < 2; i++) {
        title_at(TITLE_CARDS);
        title_choice = CHOICE_KNUCKLES;
        press(chooses[i]);
        CHECK_INT(title_mode, TITLE_CARDS_TO_GUIDE);
        CHECK_INT(title_preset, -1);
    }
    CHECK_INT(count_sounds(SE_CHOOSE), 2);
    CHECK_INT(stub_calls("stream_destroy"), 2);
    title_at(TITLE_CARDS);
    press(PDD_DGT_TB);
    CHECK_INT(title_mode, TITLE_CARDS);
}

TEST(choosing_with_x_and_y_presets_the_guide)
{
    title_at(TITLE_CARDS);
    title_choice = CHOICE_E102;
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    press(PDD_DGT_TA);
    CHECK_INT(title_preset, CHOICE_E102);
    CHECK_INT(count_sounds(SE_NOTICE), 1);
    CHECK_INT(count_sounds(SE_CHOOSE), 0);
    CHECK_INT(title_mode, TITLE_CARDS_TO_GUIDE);
    /* x or y alone does not */
    title_at(TITLE_CARDS);
    pad_held_live[0] = PDD_DGT_TY;
    press(PDD_DGT_TA);
    CHECK_INT(title_preset, -1);
    title_at(TITLE_CARDS);
    pad_held_live[0] = PDD_DGT_TX;
    press(PDD_DGT_TA);
    CHECK_INT(title_preset, -1);
}

TEST(the_cards_draw_and_fade)
{
    int i;
    int j;

    title_at(TITLE_CARDS);
    for (i = 0; i < CHOICES; i++) {
        title_card_alpha[i] = 0.5F;
    }
    title_card_alpha[CHOICE_TAILS] = 0.1F;
    title_choice = CHOICE_AMY;
    title_step();
    CHECK_INT(sprite_count, CHOICES * CARD_PIECES);
    for (i = 0; i < CHOICES; i++) {
        Bool first = i == CHOICE_SONIC || i == CHOICE_TAILS ||
                     i == CHOICE_KNUCKLES;
        Float alpha = i == CHOICE_AMY     ? 1.0F
                      : i == CHOICE_TAILS ? 0.0F
                                          : 0.3F;

        CHECK_FLOAT(title_card_alpha[i], alpha);
        for (j = 0; j < CARD_PIECES; j++) {
            struct sprite_draw *d = &sprites[(i * CARD_PIECES) + j];

            CHECK_PTR(d->tlist, first ? &c_select1_texlist : &c_select2_texlist);
            CHECK_PTR(d->tanim, title_card_texanims);
            CHECK_INT(d->n, (i * CARD_PIECES) + j);
            CHECK_FLOAT(d->pri, -10.0F - alpha);
            CHECK_INT(d->attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
            CHECK_FLOAT(d->sx, 1.25F);
            CHECK_FLOAT(d->sy, 1.0F);
            CHECK_FLOAT(d->x, SCREEN_MIDDLE_X);
            CHECK_FLOAT(d->y, 0.0F);
            CHECK_FLOAT(d->alpha, alpha);
            CHECK_FLOAT(d->red, 1.0F);
        }
    }
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[1], 0.0F);
    /* a card no longer chosen fades out in five draws */
    title_step();
    title_step();
    CHECK_FLOAT(title_card_alpha[CHOICE_SONIC], 0.0F);
    CHECK_FLOAT(title_card_alpha[CHOICE_AMY], 1.0F);
}

TEST(the_history_print)
{
    static const struct {
        int choice;
        int entry;
    } entries[] = {{CHOICE_SONIC, 0}, {CHOICE_TAILS, 1}, {CHOICE_AMY, 3},
                   {CHOICE_E102, 4},  {CHOICE_BIG, 5},   {CHOICE_KNUCKLES, 2}};
    int i;

    for (i = 0; i < CHOICES; i++) {
        Uint8 *at = &history_counts[entries[i].entry * HISTORY_SIZE];

        memset(history_counts, 0, HISTORY_CHARACTERS * HISTORY_SIZE);
        at[0] = 0x12;
        at[1] = 0x34;
        at[2] = 0x01;
        at[3] = 0xff;
        title_at(TITLE_CARDS);
        title_choice = (Sint8)entries[i].choice;
        print_count = 0;
        pad_records[0].on = PDD_DGT_KU | PDD_DGT_TY | PDD_DGT_TB;
        title_step();
#ifdef SA_US
        CHECK_INT(print_count, 0);
#else
        CHECK_INT(print_count, 5);
        CHECK_STR(prints[0].text, "- HISTORY -");
        CHECK_INT(prints[0].loc, NJM_LOCATION(28, 24));
        CHECK_STR(prints[1].text, "PLAY :     ");
        CHECK_INT(prints[1].loc, NJM_LOCATION(28, 25));
        CHECK_STR(prints[2].text, "CLEAR:     ");
        CHECK_INT(prints[2].loc, NJM_LOCATION(28, 26));
        CHECK_INT(prints[3].loc, NJM_LOCATION(34, 25));
        CHECK_INT(prints[3].value, 0x1234);
        CHECK_INT(prints[4].loc, NJM_LOCATION(34, 26));
        CHECK_INT(prints[4].value, 0x01ff);
#endif
    }
}

TEST(the_history_print_needs_its_exact_buttons)
{
    static const Uint32 buttons[] = {
        PDD_DGT_TY | PDD_DGT_TB,
        PDD_DGT_KU | PDD_DGT_TB,
        PDD_DGT_KU | PDD_DGT_TY,
        PDD_DGT_KU | PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_TX,
        PDD_DGT_KU | PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_TA,
    };
    int i;

    for (i = 0; i < 5; i++) {
        title_at(TITLE_CARDS);
        pad_records[0].on = buttons[i];
        title_step();
    }
    CHECK_INT(print_count, 0);
}

/* ---- the guide's pages ------------------------------------------------------- */

TEST(the_controls_page_shows_901_frames)
{
    title_at(TITLE_CONTROLS);
    title_choice = CHOICE_BIG;
    title_timer = PAGE_FRAMES;
    CHECK_INT(steps_while(TITLE_CONTROLS, 2000), PAGE_FRAMES + 1);
    CHECK_INT(title_mode, TITLE_CONTROLS_TO_RULES);
    CHECK_INT(title_timer, PAGE_FRAMES);
    CHECK_INT(count_sounds(SE_CHOOSE), 1);
    CHECK_INT(count_sprites(&tgs_sousa_b_texlist), 6 * (PAGE_FRAMES + 1));
#ifdef SA_US
    CHECK_INT(counted_play, -1);
#else
    CHECK_INT(counted_play, 5);
#endif
}

TEST(each_choice_counts_its_play)
{
    static const int entries[CHOICES] = {0, 1, 3, 4, 5, 2};
    int i;

    for (i = 0; i < CHOICES; i++) {
        title_at(TITLE_CONTROLS);
        title_choice = (Sint8)i;
        title_timer = 100;
        press(PDD_DGT_ST);
        CHECK_INT(title_mode, TITLE_CONTROLS_TO_RULES);
#ifdef SA_US
        CHECK_INT(counted_play, -1);
#else
        CHECK_INT(counted_play, entries[i]);
#endif
    }
}

TEST(the_pages_fade_in_and_wait_for_a_or_start)
{
    title_at(TITLE_CONTROLS);
    title_timer = 100;
    title_fade_level = 0;
    press(PDD_DGT_TB);
    CHECK_INT(title_mode, TITLE_CONTROLS);
    CHECK_INT(title_timer, 99);
    CHECK_INT(title_fade_level, 24);
    title_at(TITLE_RULES);
    title_timer = 100;
    press(PDD_DGT_KD);
    CHECK_INT(title_mode, TITLE_RULES);
    CHECK_INT(title_timer, 99);
}

TEST(the_rules_page_leaves_for_the_loading_screen)
{
    title_at(TITLE_RULES);
    title_choice = CHOICE_TAILS;
    title_press_start = &tasks[1];
    title_timer = PAGE_FRAMES;
    CHECK_INT(steps_while(TITLE_RULES, 2000), PAGE_FRAMES + 1);
    CHECK_INT(title_mode, TITLE_RULES_TO_START);
    CHECK_PTR(killed, &tasks[1]);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK(loaded("LOADING", &loading_texlist));
    CHECK_INT(count_sounds(SE_CHOOSE), 1);
    CHECK_INT(count_sprites(&tgs_sousa_t_texlist), 6 * (PAGE_FRAMES + 1));
    /* with a, at once; without a task, no kill */
    title_at(TITLE_RULES);
    title_press_start = NULL;
    killed = NULL;
    title_timer = 50;
    press(PDD_DGT_TA);
    CHECK_INT(title_mode, TITLE_RULES_TO_START);
    CHECK_PTR(killed, NULL);
}

TEST(press_start_blinks_every_32_frames)
{
    struct task *task;
    int i;

    title_at(TITLE_SHOW_TO_GUIDE);
    title_fade_level = -40;
    title_step();
    task = title_press_start;
    sprite_count = 0;
    for (i = 1; i <= 32; i++) {
        task->step(task);
        CHECK_INT(TASK_TIMER(task->work), (i * 0x800) & 0xffff);
        CHECK_FLOAT(sprites[i - 1].alpha,
                    (njSin(i * 0x800) * 0.5F) + 0.5F);
        CHECK_FLOAT(PRESS_START_ALPHA(task->work), sprites[i - 1].alpha);
    }
    CHECK_FLOAT(sprites[7].alpha, 1.0F);
    CHECK_FLOAT(sprites[23].alpha, 0.0F);
    CHECK_FLOAT(sprites[31].alpha, 0.5F);
    CHECK_PTR(sprites[0].tlist, &press_start_texlist);
    CHECK_PTR(sprites[0].tanim, title_press_start_texanim);
    CHECK_INT(sprites[0].n, 0);
    CHECK_FLOAT(sprites[0].pri, -1.0F);
    CHECK_INT(sprites[0].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_FLOAT(sprites[0].x, 512.0F);
    CHECK_FLOAT(sprites[0].y, 448.0F);
    CHECK_FLOAT(sprites[0].sx, 1.0F);
    CHECK_FLOAT(sprites[0].red, 1.0F);
    CHECK_PTR(set_texture, &press_start_texlist);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[1], 0.0F);
    CHECK_FLOAT(material[2], 0.0F);
    CHECK_FLOAT(material[3], 0.0F);
    release_count = 0;
    task->destructor(task);
    CHECK_PTR(releases[0], &press_start_texlist);
}

/* ---- the start ------------------------------------------------------------- */

TEST(start_begins_each_choices_story)
{
    static const int stories[CHOICES] = {
        CHARACTER_SONIC, CHARACTER_TAILS, CHARACTER_AMY,
        CHARACTER_E102,  CHARACTER_BIG,   CHARACTER_KNUCKLES};
    int i;

    for (i = 0; i < CHOICES; i++) {
        title_at(TITLE_START);
        title_choice = (Sint8)i;
        record.section = (Sint16)(i - 1);
        hud_hidden = 1;
        pad0.on = PDD_DGT_TX;
        CHECK_INT(title_step(), TITLE_PLAY);
        CHECK_INT(title_mode, TITLE_DONE);
        CHECK_INT(characters[i & 3], stories[i]);
        CHECK_INT(story_set_to, stories[i]);
        CHECK_INT(next_section, i - 1);
        CHECK_INT(hud_hidden, 0);
    }
    CHECK_INT(stub_calls("story_enable"), 6);
    CHECK_INT(stub_calls("task_destroy_all"), 6);
    CHECK_INT(stub_calls("stream_destroy"), 6);
    CHECK_INT(release_count, 18);
    CHECK_INT(stub_calls("progress_init"), 0);
    CHECK(count_sprites(&loading_texlist) > 0);
}

TEST(start_with_a_or_b_plays_the_choices_stage)
{
    static const struct {
        int choice;
        int stage;
        int act;
    } stages[CHOICES] = {
        {CHOICE_SONIC, STAGE_HIGHWAY, 0},   {CHOICE_TAILS, STAGE_ICECAP, 2},
        {CHOICE_AMY, STAGE_SHELTER, 0},     {CHOICE_E102, STAGE_WINDY, 0},
        {CHOICE_BIG, STAGE_BEACH, 2},       {CHOICE_KNUCKLES, STAGE_MOUNTAIN, 2},
    };
    int i;

    for (i = 0; i < CHOICES; i++) {
        title_at(TITLE_START);
        title_choice = (Sint8)stages[i].choice;
        pad0.on = PDD_DGT_TA;
        demo_event = 5;
        demo_playing = FALSE;
        recording_kind = RECORDING_OFF;
        CHECK_INT(title_step(), TITLE_PLAY);
        CHECK_INT(stage_set[0], stages[i].stage);
        CHECK_INT(stage_set[1], stages[i].act);
        CHECK_INT(characters[i & 3], title_characters[stages[i].choice]);
        CHECK_INT(recording_kind, RECORDING_PLAY);
        CHECK_INT(demo_event, DEMO_NO_EVENT);
        CHECK_INT(demo_playing, TRUE);
    }
    CHECK_INT(story_set_to, -1);
    CHECK_INT(stub_calls("story_enable"), 0);
    CHECK_INT(stub_calls("hud_reset"), 6);
    CHECK_INT(stub_calls("progress_init"), 6);
    CHECK_INT(stub_calls("demo_set_flags"), 6);
}

TEST(b_records_even_with_a)
{
    static const Uint32 held[] = {PDD_DGT_TB, PDD_DGT_TB | PDD_DGT_TA};
    int i;

    for (i = 0; i < 2; i++) {
        title_at(TITLE_START);
        pad0.on = held[i];
        recording_kind = RECORDING_OFF;
        title_step();
        CHECK_INT(recording_kind, RECORDING_RECORD);
    }
}

TEST(the_garden_mode_plays_the_station_squares_garden)
{
    title_at(TITLE_GARDEN);
    title_choice = CHOICE_KNUCKLES;
    hud_hidden = 1;
    CHECK_INT(title_step(), TITLE_PLAY);
    CHECK_INT(title_mode, TITLE_DONE);
    CHECK_INT(stage_set[0], STAGE_ALIFE_SS);
    CHECK_INT(stage_set[1], 0);
    CHECK_INT(characters[0], CHARACTER_KNUCKLES);
    CHECK_INT(hud_hidden, 0);
    CHECK_INT(release_count, 3);
    CHECK_INT(stub_calls("task_destroy_all"), 1);
}

/* ---- the fade --------------------------------------------------------------- */

TEST(fade_step_at_its_bounds)
{
    static const struct {
        int level;
        int step;
        int result;
        int after;
    } steps[] = {
        {0, 24, 0, 24},       {255, 24, 0, 279},  {256, 24, 1, 255},
        {256, 0, 0, 256},     {256, -24, 0, 232}, {-30, -24, 0, -54},
        {-31, -24, -1, 0},    {-31, 0, 0, -31},   {-31, 24, 0, -7},
        {1000, 1, 1, 255},    {-1000, -1, -1, 0}, {100, -24, 0, 76},
    };
    int i;

    for (i = 0; i < 12; i++) {
        title_fade_set(steps[i].level);
        CHECK_INT(title_fade_step(steps[i].step), steps[i].result);
        CHECK_INT(title_fade_level, steps[i].after);
    }
}

TEST(the_black_fades_alpha_by_level)
{
    static const struct {
        int level;
        int alpha;
    } fades[] = {{-100, 255}, {-1, 255}, {0, 255}, {1, 254},
                 {200, 55},   {254, 1},  {255, -1}, {400, -1}};
    int i;

    for (i = 0; i < 8; i++) {
        quads = 0;
        title_fade_set(fades[i].level);
        title_fade_draw();
        if (fades[i].alpha < 0) {
            CHECK_INT(quads, 0);
        } else {
            CHECK_INT(quads, 1);
            CHECK_INT(quad_colors[0], (Uint32)fades[i].alpha << 24);
            CHECK_INT(quad_attrs[0], NJD_FILL | NJD_TRANSPARENT);
        }
    }
}

TEST(the_white_fade_is_opaque_only_when_full)
{
    static const struct {
        int level;
        int alpha;
    } fades[] = {{-100, 255}, {0, 255}, {1, 254}, {254, 1}, {255, -1}};
    int i;

    for (i = 0; i < 5; i++) {
        quads = 0;
        title_fade_set(fades[i].level);
        title_fade_draw_white();
        if (fades[i].alpha < 0) {
            CHECK_INT(quads, 0);
        } else {
            CHECK_INT(quad_colors[0],
                      ((Uint32)fades[i].alpha << 24) | 0xffffffU);
            CHECK_INT(quad_attrs[0], fades[i].alpha == 255
                                         ? NJD_FILL
                                         : NJD_FILL | NJD_TRANSPARENT);
        }
    }
}

TEST(the_loading_screens_pieces)
{
    static const struct {
        Float sx, sy, x, y, pri;
    } pieces[6] = {
        {1.0F, 1.0F, SCREEN_MIDDLE_X, SCREEN_MIDDLE_Y, -0.9F},
        {1.0F, 1.0F, SCREEN_MIDDLE_X, SCREEN_MIDDLE_Y, -0.9F},
        {24.0F, 60.0F, 192.0F, SCREEN_MIDDLE_Y, -1.0F},
        {24.0F, 60.0F, 448.0F, SCREEN_MIDDLE_Y, -1.0F},
        {32.0F, 22.0F, SCREEN_MIDDLE_X, 176.0F, -1.0F},
        {32.0F, 22.0F, SCREEN_MIDDLE_X, 304.0F, -1.0F},
    };
    int i;

    title_fade_set(55);
    title_draw_loading();
    CHECK_INT(sprite_count, 6);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(sprites[i].tlist, &loading_texlist);
        CHECK_PTR(sprites[i].tanim, title_loading_texanims);
        CHECK_INT(sprites[i].n, i);
        CHECK_INT(sprites[i].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
        CHECK_FLOAT(sprites[i].sx, pieces[i].sx);
        CHECK_FLOAT(sprites[i].sy, pieces[i].sy);
        CHECK_FLOAT(sprites[i].x, pieces[i].x);
        CHECK_FLOAT(sprites[i].y, pieces[i].y);
        CHECK_FLOAT(sprites[i].pri, pieces[i].pri);
        CHECK_FLOAT(sprites[i].alpha, 200 * (1.0F / 255.0F));
        CHECK_FLOAT(sprites[i].red, 1.0F);
    }
    CHECK_FLOAT(material[0], 0.0F);
    /* clear at 255 and past it; opaque at 0 and below */
    title_fade_set(255);
    title_draw_loading();
    title_fade_set(256);
    title_draw_loading();
    CHECK_INT(sprite_count, 6);
    title_fade_set(-50);
    title_draw_loading();
    CHECK_FLOAT(sprites[6].alpha, 1.0F);
    title_fade_set(254);
    title_draw_loading();
    CHECK_FLOAT(sprites[12].alpha, 1 * (1.0F / 255.0F));
}

/* ---- the debug menu ----------------------------------------------------------- */

static void debug_at(Uint32 mode)
{
    title_at(TITLE_SHOW);
    title_debug = TRUE;
    title_debug_reset();
    title_mode = mode;
}

TEST(debug_reset)
{
    title_mode = TITLE_RULES;
    title_debug_stage = 7;
    title_choice = 3;
    title_debug_story = 2;
    title_music_wait = 9;
    title_debug_brightness = 0.4F;
    dat_8c1da32c = 6;
    title_debug_reset();
    CHECK_INT(title_mode, TITLE_SHOW);
    CHECK_INT(title_debug_stage, 0);
    CHECK_INT(title_choice, 0);
    CHECK_INT(title_debug_story, 0);
    CHECK_INT(title_music_wait, 0);
    CHECK_FLOAT(title_debug_brightness, 1.0F);
    CHECK_INT(dat_8c1da32c, 0);
}

TEST(the_debug_picture_waits_for_start)
{
    int i;

    debug_at(TITLE_SHOW);
    title_debug_brightness = 0.5F;
    title_step();
    CHECK_INT(title_mode, TITLE_SHOW);
    CHECK_INT(title_debug_frames, 1);
    CHECK_INT(sprite_count, 6);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(sprites[i].tlist, &title_texlist);
        CHECK_INT(sprites[i].attr, NJD_SPRITE_COLOR);
        CHECK_FLOAT(sprites[i].alpha, 0.0F);
        CHECK_FLOAT(sprites[i].red, 0.5F);
        CHECK_FLOAT(sprites[i].pri, -10.0F);
        CHECK_INT(sprites[i].n, i);
    }
    CHECK_FLOAT(material[1], 0.0F);
    /* the debug menu plays no music and steps no tasks */
    CHECK_INT(musics, 0);
    CHECK_INT(stub_calls("task_step_all"), 0);
    pad_records[0].on = PDD_DGT_ST;
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    title_step();
    CHECK_INT(title_mode, TITLE_CARDS);
}

TEST(the_debug_picture_quits_with_x_and_y)
{
    debug_at(TITLE_SHOW);
    pad_held_live[0] = PDD_DGT_TX;
    title_step();
    CHECK_INT(title_mode, TITLE_SHOW);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    title_step();
    CHECK_INT(title_mode, TITLE_QUIT);
    CHECK_INT(title_step(), TITLE_STAGE_SELECT);
    CHECK_INT(title_mode, TITLE_DONE);
    CHECK_INT(release_count, 1);
    CHECK_PTR(releases[0], &title_texlist);
    /* past the end, it quits again */
    CHECK_INT(title_step(), 0);
    CHECK_INT(title_mode, TITLE_QUIT);
}

TEST(the_character_column_dims_the_picture_to_0_4)
{
    int i;

    debug_at(TITLE_CARDS);
    {
        Float expected = 1.0F;

        for (i = 0; i < 30; i++) {
            title_step();
            expected += -0.02F;
            CHECK_FLOAT(title_debug_brightness, expected);
        }
    }
    for (i = 0; i < 2; i++) {
        title_step();
    }
    CHECK(title_debug_brightness <= 0.4001F);
    title_step();
    CHECK_FLOAT(title_debug_brightness, DEBUG_DIM);
    title_debug_brightness = 0.41F;
    title_step();
    CHECK_FLOAT(title_debug_brightness, 0.39F);
    title_step();
    CHECK_FLOAT(title_debug_brightness, DEBUG_DIM);
}

TEST(the_character_column_moves_and_wraps)
{
    static const struct {
        int from;
        Uint32 press;
        int to;
    } moves[] = {{0, PDD_DGT_KD, 1}, {5, PDD_DGT_KD, 0}, {0, PDD_DGT_KU, 5},
                 {3, PDD_DGT_KU, 2}, {3, PDD_DGT_KU | PDD_DGT_KD, 2},
                 {3, PDD_DGT_KL, 3}, {3, PDD_DGT_KR, 3}};
    int i;

    for (i = 0; i < 7; i++) {
        debug_at(TITLE_CARDS);
        title_choice = (Sint8)moves[i].from;
        sound_count = 0;
        press(moves[i].press);
        CHECK_INT(title_choice, moves[i].to);
        CHECK_INT(count_sounds(SE_MOVE), moves[i].from != moves[i].to);
        CHECK_INT(title_mode, TITLE_CARDS);
    }
}

TEST(the_character_column_goes_right_starts_or_quits)
{
    debug_at(TITLE_CARDS);
    press(PDD_DGT_TR);
    CHECK_INT(title_mode, TITLE_DEBUG_STAGES);
    debug_at(TITLE_CARDS);
    press(PDD_DGT_TL);
    CHECK_INT(title_mode, TITLE_CARDS);
    debug_at(TITLE_CARDS);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    press(PDD_DGT_TA | PDD_DGT_TR);
    CHECK_INT(title_mode, TITLE_START);
    CHECK_INT(count_sounds(SE_CHOOSE), 1);
    press(0);
    debug_at(TITLE_CARDS);
    press(PDD_DGT_TR);
    debug_at(TITLE_CARDS);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    press(PDD_DGT_TR);
    CHECK_INT(title_mode, TITLE_QUIT);
}

TEST(the_character_column_prints)
{
    static const char *names[] = {"SONIC", "MILES", "KNUCKLES",
                                  "BIG",   "AMY",   "E-102"};
    int i;

    debug_at(TITLE_CARDS);
    title_choice = 2;
    title_step();
    CHECK_STR(printed_at(NJM_LOCATION(4, 8))->text, "CHARACTER");
    CHECK_INT(printed_at(NJM_LOCATION(4, 8))->color, COLUMN_TEXT);
    for (i = 0; i < 6; i++) {
        const struct printed *p = printed_at(NJM_LOCATION(4, 10 + i));

        CHECK_STR(p->text, names[i]);
        CHECK_INT(p->color, i == 2 ? COLUMN_PICK : COLUMN_TEXT);
    }
    CHECK(printed_at(NJM_LOCATION(4, 16)) == NULL);
    CHECK_INT(print_color, COLOR_WHITE);
    /* from the stage column, dim */
    debug_at(TITLE_DEBUG_STAGES);
    title_choice = 0;
    title_step();
    CHECK_INT(printed_at(NJM_LOCATION(4, 8))->color, COLUMN_TEXT_DIM);
    CHECK_INT(printed_at(NJM_LOCATION(4, 10))->color, COLUMN_PICK_DIM);
    CHECK_INT(printed_at(NJM_LOCATION(4, 11))->color, COLUMN_TEXT_DIM);
}

TEST(the_stage_column_moves_and_wraps)
{
    static const struct {
        int from;
        Uint32 press;
        Uint32 held;
        int to;
    } moves[] = {
        {0, PDD_DGT_KD, 0, 1},  {0, 0, PDD_DGT_KR, 1},  {75, PDD_DGT_KD, 0, 0},
        {75, 0, PDD_DGT_KR, 0}, {0, PDD_DGT_KU, 0, 75}, {0, 0, PDD_DGT_KL, 75},
        {9, PDD_DGT_KU, 0, 8},  {9, PDD_DGT_KD, PDD_DGT_KL, 8},
        {9, 0, PDD_DGT_KL | PDD_DGT_KR, 8}, {9, PDD_DGT_KL, 0, 9},
        {9, 0, PDD_DGT_KU, 9},
    };
    int i;

    for (i = 0; i < 11; i++) {
        debug_at(TITLE_DEBUG_STAGES);
        title_debug_stage = (Sint8)moves[i].from;
        pad_held_live[0] = moves[i].held;
        sound_count = 0;
        press(moves[i].press);
        CHECK_INT(title_debug_stage, moves[i].to);
        CHECK_INT(count_sounds(SE_MOVE), moves[i].from != moves[i].to);
    }
}

TEST(the_stage_column_goes_left_right_starts_or_quits)
{
    debug_at(TITLE_DEBUG_STAGES);
    press(PDD_DGT_TR);
    CHECK_INT(title_mode, TITLE_DEBUG_STORIES);
    debug_at(TITLE_DEBUG_STAGES);
    press(PDD_DGT_TL);
    CHECK_INT(title_mode, TITLE_CARDS);
    debug_at(TITLE_DEBUG_STAGES);
    press(PDD_DGT_TR | PDD_DGT_TL);
    CHECK_INT(title_mode, TITLE_DEBUG_STORIES);
    debug_at(TITLE_DEBUG_STAGES);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    press(PDD_DGT_ST);
    CHECK_INT(title_mode, TITLE_START);
    debug_at(TITLE_DEBUG_STAGES);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    press(PDD_DGT_TL);
    CHECK_INT(title_mode, TITLE_QUIT);
    debug_at(TITLE_DEBUG_STAGES);
    pad_held_live[0] = PDD_DGT_TY;
    press(0);
    CHECK_INT(title_mode, TITLE_DEBUG_STAGES);
}

TEST(the_stage_column_shows_13_rows_around_the_pick)
{
    static const int picks[] = {0, 3, 40, 75};
    int k;

    for (k = 0; k < 4; k++) {
        int i;

        debug_at(TITLE_DEBUG_STAGES);
        title_debug_stage = (Sint8)picks[k];
        print_count = 0;
        title_step();
        CHECK_STR(printed_at(NJM_LOCATION(16, 8))->text, "STAGE SELECT");
        CHECK_INT(printed_at(NJM_LOCATION(16, 8))->color, COLUMN_TEXT);
        for (i = 0; i < DEBUG_ROWS; i++) {
            const struct printed *p = printed_at(NJM_LOCATION(16, 10 + i));
            int line = (picks[k] + DEBUG_STAGES - DEBUG_ROWS_ABOVE + i) %
                       DEBUG_STAGES;

            CHECK_STR(p->text, "@");
            CHECK_INT(p->value, STAGE_ACT(title_debug_stages[line][0],
                                          title_debug_stages[line][1]));
            CHECK_INT(p->color, i == DEBUG_ROWS_ABOVE ? COLUMN_PICK : COLUMN_TEXT);
        }
        CHECK(printed_at(NJM_LOCATION(16, 23)) == NULL);
    }
    /* dim from the character column */
    debug_at(TITLE_CARDS);
    title_step();
    CHECK_INT(printed_at(NJM_LOCATION(16, 15))->color, COLUMN_PICK_DIM);
    CHECK_INT(printed_at(NJM_LOCATION(16, 14))->color, COLUMN_TEXT_DIM);
}

TEST(the_arrows_blink_every_16_frames)
{
    int frame;

    debug_at(TITLE_DEBUG_STAGES);
    title_debug_frames = 0;
    for (frame = 1; frame <= 64; frame++) {
        const struct printed *p;

        print_count = 0;
        title_step();
        p = printed_at(NJM_LOCATION(34, 16));
        if (frame & ARROW_BLINK) {
            CHECK(p == NULL);
        } else {
            CHECK_STR(p->text, ">>");
            CHECK_INT(p->color, COLOR_ARROW);
        }
        CHECK(printed_at(NJM_LOCATION(2, 16)) == NULL);
    }
    CHECK_INT(print_color, COLOR_WHITE);
    debug_at(TITLE_DEBUG_STORIES);
    title_debug_frames = 0;
    print_count = 0;
    title_step();
    CHECK_STR(printed_at(NJM_LOCATION(2, 16))->text, "<<");
    CHECK_INT(printed_at(NJM_LOCATION(2, 16))->color, COLOR_ARROW);
    CHECK(printed_at(NJM_LOCATION(34, 16)) == NULL);
    CHECK_INT(print_color, COLOR_WHITE);
    title_debug_frames = ARROW_BLINK - 1;
    print_count = 0;
    title_step();
    CHECK(printed_at(NJM_LOCATION(2, 16)) == NULL);
    /* the character column has the right arrow */
    debug_at(TITLE_CARDS);
    title_debug_frames = 0;
    title_step();
    CHECK(printed_at(NJM_LOCATION(34, 16)) != NULL);
}

TEST(the_story_column_moves_wraps_and_prints)
{
    static const struct {
        int from;
        Uint32 press;
        Uint32 held;
        int to;
    } moves[] = {
        {0, PDD_DGT_KD, 0, 1}, {5, 0, PDD_DGT_KR, 0}, {0, PDD_DGT_KU, 0, 5},
        {0, 0, PDD_DGT_KL, 5}, {3, PDD_DGT_KD, PDD_DGT_KL, 2},
        {3, PDD_DGT_KR, 0, 3},
    };
    int i;

    for (i = 0; i < 6; i++) {
        debug_at(TITLE_DEBUG_STORIES);
        title_debug_story = (Sint8)moves[i].from;
        pad_held_live[0] = moves[i].held;
        sound_count = 0;
        print_count = 0;
        press(moves[i].press);
        CHECK_INT(title_debug_story, moves[i].to);
        CHECK_INT(count_sounds(SE_MOVE), moves[i].from != moves[i].to);
        CHECK_INT(title_mode, TITLE_DEBUG_STORIES);
        CHECK_STR(printed_at(NJM_LOCATION(6, 8))->text, "ADV SEQUENCE");
        CHECK_INT(printed_at(NJM_LOCATION(6, 8))->color, COLUMN_TEXT);
        CHECK_INT(printed_at(NJM_LOCATION(6, 10 + moves[i].to))->color,
                  COLUMN_PICK);
        CHECK_INT(printed_at(NJM_LOCATION(6, 10 + ((moves[i].to + 1) % 6)))->color,
                  COLUMN_TEXT);
        CHECK_STR(printed_at(NJM_LOCATION(14, 10 + moves[i].to))->text, "STORY");
        CHECK_STR(printed_at(NJM_LOCATION(6, 12))->text, "KNUCKLES");
        CHECK(printed_at(NJM_LOCATION(6, 16)) == NULL);
    }
    CHECK_INT(print_color, COLOR_WHITE);
}

TEST(the_story_column_goes_left_or_quits)
{
    debug_at(TITLE_DEBUG_STORIES);
    press(PDD_DGT_TL);
    CHECK_INT(title_mode, TITLE_DEBUG_STAGES);
    debug_at(TITLE_DEBUG_STORIES);
    press(PDD_DGT_TR);
    CHECK_INT(title_mode, TITLE_DEBUG_STORIES);
    debug_at(TITLE_DEBUG_STORIES);
    pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
    press(PDD_DGT_TL);
    CHECK_INT(title_mode, TITLE_QUIT);
    CHECK_INT(next_section, -100);
}

TEST(the_story_column_sets_the_character_columns_story)
{
    static const int debug_characters[6] = {
        CHARACTER_SONIC, CHARACTER_TAILS, CHARACTER_KNUCKLES,
        CHARACTER_BIG,   CHARACTER_AMY,   CHARACTER_E102};
    int i;

    for (i = 0; i < 6; i++) {
        debug_at(TITLE_DEBUG_STORIES);
        title_choice = (Sint8)i;
        title_debug_story = (Sint8)((i + 2) % 6);
        next_section = -100;
        pad_held_live[0] = PDD_DGT_TX | PDD_DGT_TY;
        press(PDD_DGT_TA);
        CHECK_INT(title_mode, TITLE_START);
        CHECK_INT(story_set_to, debug_characters[i]);
        CHECK_INT(characters[i & 3], debug_characters[i]);
        CHECK_INT(next_section, 0);
    }
    CHECK_INT(count_sounds(SE_CHOOSE), 6);
}

TEST(the_debug_start_plays_the_stage_picked_without_a_story)
{
    static const struct {
        int choice;
        int stage;
        int character;
    } picks[] = {{0, 0, CHARACTER_SONIC}, {3, 27, CHARACTER_BIG},
                 {5, 70, CHARACTER_E102}, {2, 75, CHARACTER_KNUCKLES}};
    int i;

    for (i = 0; i < 4; i++) {
        debug_at(TITLE_START);
        title_choice = (Sint8)picks[i].choice;
        title_debug_stage = (Sint8)picks[i].stage;
        character_count = 0;
        release_count = 0;
        CHECK_INT(title_step(), TITLE_PLAY);
        CHECK_INT(title_mode, TITLE_DONE);
        CHECK_INT(stage_set[0], title_debug_stages[picks[i].stage][0]);
        CHECK_INT(stage_set[1], title_debug_stages[picks[i].stage][1]);
        CHECK_INT(characters[0], picks[i].character);
        CHECK_INT(release_count, 1);
        CHECK_PTR(releases[0], &title_texlist);
    }
    CHECK_INT(stub_calls("story_disable"), 4);
    CHECK_INT(stage_set[0], 0);
}

TEST(debug_modes_out_of_its_set_quit)
{
    static const Uint32 modes[] = {TITLE_DONE, TITLE_RULES, TITLE_DEMO, 99};
    int i;

    for (i = 0; i < 4; i++) {
        debug_at(modes[i]);
        CHECK_INT(title_step(), 0);
        CHECK_INT(title_mode, TITLE_QUIT);
    }
}

/* ---- the tables ------------------------------------------------------------- */

TEST(the_tables)
{
    int i;

    CHECK_INT(title_characters[CHOICE_SONIC], CHARACTER_SONIC);
    CHECK_INT(title_characters[CHOICE_KNUCKLES], CHARACTER_KNUCKLES);
    CHECK_INT(title_debug_stages[72][0], STAGE_ALIFE_RACE);
    for (i = 73; i < DEBUG_STAGES; i++) {
        CHECK_INT(title_debug_stages[i][0], 0);
        CHECK_INT(title_debug_stages[i][1], 0);
    }
    CHECK_INT(title_preset, -1);
    CHECK_INT(title_fade_white, 0);
    CHECK_INT(dat_8c1da32c, 0);
    CHECK_INT(dat_8c1d9e8c[5], STAGE_ACT(STAGE_CHAOS2, 0));
    CHECK_PTR(title_guide_texlists[CHOICE_KNUCKLES], &tgs_sousa_k_texlist);
}
