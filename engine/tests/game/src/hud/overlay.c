/* overlays, src/hud/overlay.c: the mission card each character and stage
 * pick by the emblems won, its gates on stage, trial and character, its
 * widen, grow, hold and fade with the draw at each step, the press start's
 * pulse, and the pause menu's tiled back, banner and choices with the one
 * under the cursor larger and framed, and in the US release the card's and
 * the pause words' languages */
#include "check.h"

#include <string.h>

#include "hud/overlay.c"

/* ---- emblems, stages and characters ------------------------------------------ */

static Bool won[3]; /* by mission: A, B, C */
static int checks;
static int check_character;
static int check_stage;

Bool emblem_check_mission(struct save *save, int character, int stage,
                          int mission)
{
    CHECK_PTR(save, &saves[save_slot]);
    check_character = character;
    check_stage = stage;
    checks++;
    return won[mission];
}

static Uint16 stage_act;
static int character_now;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

int get_character(void)
{
    return character_now;
}

/* ---- textures, sprites and quads ---------------------------------------------- */

static NJS_TEXLIST *loaded;
static int loads;
static NJS_TEXLIST *released;
static int releases;
static NJS_TEXLIST *texlist_now;

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    loaded = texlist;
    loads++;
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released = texlist;
    releases++;
    return 1;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texlist_now = texlist;
    return 1;
}

static int blend_modes[8][2];
static int blend_count;

void njColorBlendingMode(Int target, Int mode)
{
    blend_modes[blend_count & 7][0] = target;
    blend_modes[blend_count & 7][1] = mode;
    blend_count++;
}

static NJS_ARGB materials[512];
static int material_count;

void njSetConstantMaterial(NJS_ARGB *mat)
{
    materials[material_count++ & 511] = *mat;
}

static NJS_SPRITE sprite_seen;
static Int sprite_n;
static Float sprite_pri;
static Uint32 sprite_attr;
static int sprites;
static NJS_TEXLIST *sprite_texlist_set;
static int sprite_material; /* the material count at the draw */

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    sprite_seen = *sp;
    sprite_n = n;
    sprite_pri = pri;
    sprite_attr = attr;
    sprite_texlist_set = texlist_now;
    sprite_material = material_count;
    sprites++;
}

struct drawn {
    NJS_TEXTURE_VTX vtx[4];
    Int count;
    Int tex;
    Int flag;
    int material; /* the material count at the draw */
};

static struct drawn drawn[512];
static int drawn_count;

void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag)
{
    struct drawn *d = &drawn[drawn_count++ & 511];

    memcpy(d->vtx, polygon, sizeof d->vtx);
    d->count = count;
    d->tex = tex;
    d->flag = flag;
    d->material = material_count;
}

/* ---- tasks -------------------------------------------------------------------- */

static struct task card_task;
static struct task_work card_task_work;
static int create_flags;
static int create_level;
static int creates;
static int kills;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *))
{
    memset(&card_task, 0, sizeof card_task);
    memset(&card_task_work, 0x5a, sizeof card_task_work);
    card_task.work = &card_task_work;
    card_task.step = step;
    create_flags = flags;
    create_level = level;
    creates++;
    return &card_task;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &card_task);
    kills++;
}

/* ---- helpers ------------------------------------------------------------------- */

static void at(int stage, int character)
{
    stage_act = (Uint16)STAGE_ACT(stage, 0);
    character_now = character;
}

static void win(Bool a, Bool b, Bool c)
{
    won[MISSION_A] = a;
    won[MISSION_B] = b;
    won[MISSION_C] = c;
}

static NJS_TEXNAME *card_texture(int card)
{
#ifdef SA_US
    return &mission_card_textures_jp[card];
#else
    return &mission_card_textures[card];
#endif
}

static void step(void)
{
    card_task.step(&card_task);
}

/* ---- picking the card ---------------------------------------------------------- */

struct pick {
    int character;
    int stage;
    int c; /* the card with no emblem */
    int b; /* with C's */
    int a; /* with B's */
};

static const struct pick picks[] = {
    {CHARACTER_SONIC, STAGE_BEACH, CARD_S_TAILS, CARD_S_RINGBOX, CARD_S_2MIN},
    {CHARACTER_SONIC, STAGE_WINDY, CARD_S_EMEWIND, CARD_S_RINGBOX,
     CARD_S_3MIN},
    {CHARACTER_SONIC, STAGE_TWINKLE, CARD_S_BOX, CARD_S_RINGBOX, CARD_S_3MIN},
    {CHARACTER_SONIC, STAGE_HIGHWAY, CARD_S_BOX, CARD_S_RINGBOX, CARD_S_2MINH},
    {CHARACTER_SONIC, STAGE_MOUNTAIN, CARD_S_EGGC, CARD_S_RINGBOX,
     CARD_S_3MIN},
    {CHARACTER_SONIC, STAGE_SKY_DECK, CARD_S_BOX, CARD_S_RINGBOX, CARD_S_5MIN},
    {CHARACTER_SONIC, STAGE_RUIN, CARD_S_ISEKI, CARD_S_RINGBOX, CARD_S_4MINH},
    {CHARACTER_SONIC, STAGE_ICECAP, CARD_S_EMESNOW, CARD_S_RINGBOX,
     CARD_S_4MIN},
    {CHARACTER_SONIC, STAGE_CASINO, CARD_S_EMECASINO, CARD_S_RINGBOX,
     CARD_S_5MIN},
    {CHARACTER_SONIC, STAGE_FINAL, CARD_S_FEGG, CARD_S_RINGBOX, CARD_S_4MINH},
    {CHARACTER_SONIC, STAGE_SHELTER, CARD_S_BOX, CARD_S_RINGBOX, CARD_S_3MIN},
    /* Eggman, Tikal and any other get Sonic's */
    {CHARACTER_EGGMAN, STAGE_BEACH, CARD_S_TAILS, CARD_S_RINGBOX, CARD_S_2MIN},
    {CHARACTER_TIKAL, STAGE_CASINO, CARD_S_EMECASINO, CARD_S_RINGBOX,
     CARD_S_5MIN},
    {8, STAGE_RUIN, CARD_S_ISEKI, CARD_S_RINGBOX, CARD_S_4MINH},
    {CHARACTER_TAILS, STAGE_WINDY, CARD_T_EMEWIND, CARD_T_RINGSONIC,
     CARD_T_FASTSONIC},
    {CHARACTER_TAILS, STAGE_CASINO, CARD_T_EMECASINO, CARD_T_RINGSONIC,
     CARD_T_FASTSONIC},
    {CHARACTER_TAILS, STAGE_ICECAP, CARD_T_EMESNOW, CARD_T_RINGSONIC,
     CARD_T_FASTSONIC},
    {CHARACTER_TAILS, STAGE_HIGHWAY, CARD_T_MISS, CARD_T_RINGEGG,
     CARD_T_FASTEGG},
    {CHARACTER_TAILS, STAGE_SKY_DECK, CARD_T_BOX, CARD_T_RINGSONIC,
     CARD_T_FASTSONIC},
    {CHARACTER_KNUCKLES, STAGE_CASINO, CARD_K_3EME, CARD_K_NOHINT,
     CARD_K_1MIN},
    {CHARACTER_KNUCKLES, STAGE_SKY_DECK, CARD_K_3EME, CARD_K_NOHINT,
     CARD_K_2MIN},
    {CHARACTER_AMY, STAGE_TWINKLE, CARD_A_BALZERO, CARD_A_BALRING,
     CARD_A_ATWI},
    {CHARACTER_AMY, STAGE_SHELTER, CARD_A_BALZERO, CARD_A_BALRING,
     CARD_A_AHOT},
    {CHARACTER_AMY, STAGE_FINAL, CARD_A_BALZERO, CARD_A_BALRING, CARD_A_AFIN},
    {CHARACTER_E102, STAGE_FINAL, CARD_G_SONICD, CARD_G_BFIN, CARD_G_AFIN},
    {CHARACTER_E102, STAGE_BEACH, CARD_G_FROG, CARD_G_BEME, CARD_G_AEME},
    {CHARACTER_E102, STAGE_MOUNTAIN, CARD_G_104, CARD_G_BRED, CARD_G_ARED},
    {CHARACTER_E102, STAGE_SHELTER, CARD_G_105, CARD_G_BHOT, CARD_G_AHOT},
    {CHARACTER_E102, STAGE_WINDY, CARD_G_103, CARD_G_BWIN, CARD_G_AWIN},
    {CHARACTER_BIG, STAGE_ICECAP, CARD_BIG_FROG, CARD_BIG_1K, CARD_BIG_2K},
};

TEST(each_character_and_stage_picks_c_then_b_then_a)
{
    size_t i;

    for (i = 0; i < sizeof picks / sizeof picks[0]; i++) {
        const struct pick *p = &picks[i];

        win(FALSE, FALSE, FALSE);
        CHECK_INT(mission_card_find(p->character, p->stage), p->c);
        CHECK_INT(check_character, p->character);
        CHECK_INT(check_stage, p->stage);
        win(FALSE, FALSE, TRUE);
        CHECK_INT(mission_card_find(p->character, p->stage), p->b);
        /* B's emblem decides, whatever C's */
        win(FALSE, TRUE, TRUE);
        CHECK_INT(mission_card_find(p->character, p->stage), p->a);
        win(FALSE, TRUE, FALSE);
        CHECK_INT(mission_card_find(p->character, p->stage), p->a);
        /* A's emblem means no card */
        win(TRUE, FALSE, FALSE);
        CHECK_INT(mission_card_find(p->character, p->stage), -1);
    }
}

TEST(the_first_check_is_a_then_b_then_c)
{
    win(FALSE, FALSE, FALSE);
    checks = 0;
    mission_card_find(CHARACTER_BIG, STAGE_ICECAP);
    CHECK_INT(checks, 3);
    win(FALSE, TRUE, FALSE);
    checks = 0;
    mission_card_find(CHARACTER_BIG, STAGE_ICECAP);
    CHECK_INT(checks, 2);
    win(TRUE, FALSE, FALSE);
    checks = 0;
    mission_card_find(CHARACTER_BIG, STAGE_ICECAP);
    CHECK_INT(checks, 1);
}

/* ---- creating the card ----------------------------------------------------------- */

TEST(create_loads_the_card_and_starts_its_task)
{
    at(STAGE_TWINKLE, CHARACTER_AMY);
    win(FALSE, FALSE, TRUE);
    mission_card_create();
    CHECK_INT(creates, 1);
    CHECK_INT(create_flags, TASK_WORK);
    CHECK_INT(create_level, 1);
    CHECK(card_task.step == mission_card_step);
    CHECK(card_task.destructor == mission_card_destroy);
    CHECK_PTR(mission_card_texlist.textures, card_texture(CARD_A_BALRING));
    CHECK_INT(mission_card_texlist.nbTexture, 1);
    CHECK_PTR(loaded, &mission_card_texlist);
    CHECK_INT(WORK(&card_task)->mode, CARD_INIT);
    CHECK_INT(WORK(&card_task)->character, CHARACTER_AMY);
    CHECK_INT(WORK(&card_task)->timer, 120);
    CHECK_FLOAT(WORK(&card_task)->x, 320.0F);
    CHECK_FLOAT(WORK(&card_task)->y, 360.0F);
    card_task.destructor(&card_task);
    CHECK_PTR(released, &mission_card_texlist);
}

TEST(create_reads_the_stage_from_the_high_byte)
{
    stage_act = (Uint16)STAGE_ACT(STAGE_ICECAP, 3);
    character_now = CHARACTER_BIG;
    win(FALSE, FALSE, FALSE);
    mission_card_create();
    CHECK_INT(check_stage, STAGE_ICECAP);
    CHECK_PTR(mission_card_texlist.textures, card_texture(CARD_BIG_FROG));
}

TEST(create_skips_stages_outside_the_action_stages)
{
    static const int stages[] = {STAGE_PRACTICE, STAGE_ACTION_LAST + 1, 0x40,
                                 0xff};
    int i;

    win(FALSE, FALSE, FALSE);
    for (i = 0; i < 4; i++) {
        at(stages[i], CHARACTER_SONIC);
        mission_card_create();
    }
    CHECK_INT(creates, 0);
    CHECK_INT(loads, 0);
    CHECK_INT(checks, 0);
    at(STAGE_BEACH, CHARACTER_SONIC);
    mission_card_create();
    at(STAGE_ACTION_LAST, CHARACTER_SONIC);
    mission_card_create();
    CHECK_INT(creates, 2);
}

TEST(create_skips_the_icecap_mini_game_trial)
{
    win(FALSE, FALSE, FALSE);
    at(STAGE_ICECAP, CHARACTER_SONIC);
    game_mode = GAME_MODE_TRIAL;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    mission_card_create();
    CHECK_INT(creates, 0);
    /* another trial, another mode or another stage shows it */
    menu_state.trial[0] = 0;
    mission_card_create();
    CHECK_INT(creates, 1);
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    game_mode = GAME_MODE_TRIAL + 1;
    mission_card_create();
    CHECK_INT(creates, 2);
    game_mode = GAME_MODE_TRIAL;
    at(STAGE_CASINO, CHARACTER_SONIC);
    mission_card_create();
    CHECK_INT(creates, 3);
}

TEST(create_skips_tails_in_the_beach_and_the_mountain)
{
    win(FALSE, FALSE, FALSE);
    at(STAGE_BEACH, CHARACTER_TAILS);
    mission_card_create();
    at(STAGE_MOUNTAIN, CHARACTER_TAILS);
    mission_card_create();
    CHECK_INT(creates, 0);
    at(STAGE_MOUNTAIN, CHARACTER_SONIC);
    mission_card_create();
    at(STAGE_BEACH, CHARACTER_SONIC);
    mission_card_create();
    at(STAGE_WINDY, CHARACTER_TAILS);
    mission_card_create();
    CHECK_INT(creates, 3);
}

TEST(create_skips_a_stage_whose_a_is_won)
{
    win(TRUE, TRUE, TRUE);
    at(STAGE_WINDY, CHARACTER_SONIC);
    mission_card_create();
    mission_card_create_score();
    CHECK_INT(creates, 0);
    CHECK_INT(loads, 0);
}

TEST(the_score_card_is_shorter_and_centered)
{
    at(STAGE_HIGHWAY, CHARACTER_TAILS);
    win(FALSE, FALSE, FALSE);
    mission_card_create_score();
    CHECK_INT(create_flags, TASK_WORK);
    CHECK_INT(create_level, 1);
    CHECK(card_task.step == mission_card_step);
    CHECK(card_task.destructor == mission_card_destroy);
    CHECK_PTR(mission_card_texlist.textures, card_texture(CARD_T_MISS));
    CHECK_INT(mission_card_texlist.nbTexture, 1);
    CHECK_PTR(loaded, &mission_card_texlist);
    CHECK_INT(WORK(&card_task)->mode, CARD_INIT);
    CHECK_INT(WORK(&card_task)->character, CHARACTER_TAILS);
    CHECK_INT(WORK(&card_task)->timer, 60);
    CHECK_FLOAT(WORK(&card_task)->x, 320.0F);
    CHECK_FLOAT(WORK(&card_task)->y, 240.0F);
}

TEST(the_score_card_has_fewer_gates)
{
    win(FALSE, FALSE, FALSE);
    at(STAGE_PRACTICE, CHARACTER_SONIC);
    mission_card_create_score();
    at(STAGE_ACTION_LAST + 1, CHARACTER_SONIC);
    mission_card_create_score();
    CHECK_INT(creates, 0);
    /* Tails in the beach and the mountain, and the mini game trial */
    at(STAGE_BEACH, CHARACTER_TAILS);
    mission_card_create_score();
    at(STAGE_MOUNTAIN, CHARACTER_TAILS);
    mission_card_create_score();
    game_mode = GAME_MODE_TRIAL;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    at(STAGE_ICECAP, CHARACTER_SONIC);
    mission_card_create_score();
    CHECK_INT(creates, 3);
    at(STAGE_ACTION_LAST, CHARACTER_SONIC);
    mission_card_create_score();
    CHECK_INT(creates, 4);
}

/* ---- the card's steps ------------------------------------------------------------- */

static void make_card(void)
{
    at(STAGE_TWINKLE, CHARACTER_SONIC);
    win(FALSE, FALSE, FALSE);
    mission_card_create();
}

TEST(the_first_step_readies_and_draws_the_card)
{
    make_card();
    WORK(&card_task)->scale_x = 5.0F;
    WORK(&card_task)->scale_y = 5.0F;
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_WIDEN);
    CHECK_FLOAT(WORK(&card_task)->scale_x, 0.0F);
    CHECK_FLOAT(WORK(&card_task)->scale_y, 0.0F);
    CHECK_FLOAT(WORK(&card_task)->alpha, 1.0F);
    CHECK_INT(sprites, 1);
    CHECK_PTR(sprite_seen.tlist, &mission_card_texlist);
    CHECK_PTR(sprite_seen.tanim, &mission_card_texanim);
    CHECK_FLOAT(sprite_seen.sx, 0.0F);
    CHECK_FLOAT(sprite_seen.sy, 0.0F);
    CHECK_FLOAT(sprite_seen.p.x, 320.0F);
    CHECK_FLOAT(sprite_seen.p.y, 360.0F);
    CHECK_INT(sprite_n, 0);
    CHECK_FLOAT(sprite_pri, 0.0F);
    CHECK_INT(sprite_attr, NJD_SPRITE_COLOR | NJD_SPRITE_ALPHA);
    CHECK_PTR(sprite_texlist_set, &mission_card_texlist);
    CHECK_INT(blend_count, 2);
    CHECK_INT(blend_modes[0][0], NJD_SOURCE_COLOR);
    CHECK_INT(blend_modes[0][1], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blend_modes[1][0], NJD_DESTINATION_COLOR);
    CHECK_INT(blend_modes[1][1], NJD_COLOR_BLENDING_INVSRCALPHA);
    /* drawn in white at the card's alpha, then the material cleared */
    CHECK_INT(sprite_material, 1);
    CHECK_INT(material_count, 2);
    CHECK_FLOAT(materials[0].a, 1.0F);
    CHECK_FLOAT(materials[0].r, 1.0F);
    CHECK_FLOAT(materials[0].g, 1.0F);
    CHECK_FLOAT(materials[0].b, 1.0F);
    CHECK_FLOAT(materials[1].a, 0.0F);
    CHECK_FLOAT(materials[1].r, 0.0F);
    CHECK_FLOAT(materials[1].g, 0.0F);
    CHECK_FLOAT(materials[1].b, 0.0F);
}

/* the steps a scale growing by 0.05 takes to reach 1 */
static int steps_to_one(void)
{
    Float scale = 0.0F;
    int n = 0;

    while (scale < 1.0F) {
        scale += 0.05F;
        n++;
    }
    return n;
}

/* a scale that lands on exactly 1 ends its stage then */
TEST(a_scale_landing_on_exactly_1_ends_its_stage)
{
    make_card();
    step();
    WORK(&card_task)->scale_x = 0.75F;
    step();
    CHECK_FLOAT(WORK(&card_task)->scale_x, 0.8F);
    WORK(&card_task)->scale_x = 1.0F - 0.05F;
    CHECK_FLOAT(WORK(&card_task)->scale_x + 0.05F, 1.0F);
    step();
    CHECK_FLOAT(WORK(&card_task)->scale_x, 1.0F);
    CHECK_INT(WORK(&card_task)->mode, CARD_GROW);
    WORK(&card_task)->scale_y = 1.0F - 0.05F;
    step();
    CHECK_FLOAT(WORK(&card_task)->scale_y, 1.0F);
    CHECK_INT(WORK(&card_task)->mode, CARD_HOLD);
}

TEST(the_card_widens_then_grows)
{
    int n = steps_to_one();
    int i;

    make_card();
    step();
    for (i = 1; i < n; i++) {
        step();
        CHECK_INT(WORK(&card_task)->mode, CARD_WIDEN);
        CHECK_FLOAT(WORK(&card_task)->scale_y, 0.0F);
        CHECK(WORK(&card_task)->scale_x < 1.0F);
    }
    CHECK(n >= 20 && n <= 21);
    CHECK_FLOAT(sprite_seen.sx, WORK(&card_task)->scale_x);
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_GROW);
    CHECK_FLOAT(WORK(&card_task)->scale_x, 1.0F);
    CHECK_FLOAT(sprite_seen.sx, 1.0F);
    for (i = 1; i < n; i++) {
        step();
        CHECK_INT(WORK(&card_task)->mode, CARD_GROW);
    }
    CHECK_FLOAT(sprite_seen.sy, WORK(&card_task)->scale_y);
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_HOLD);
    CHECK_FLOAT(WORK(&card_task)->scale_y, 1.0F);
    CHECK_INT(WORK(&card_task)->timer, 120);
}

TEST(a_widen_past_one_clamps)
{
    make_card();
    WORK(&card_task)->mode = CARD_WIDEN;
    WORK(&card_task)->scale_x = 1.5F;
    step();
    CHECK_FLOAT(WORK(&card_task)->scale_x, 1.0F);
    CHECK_INT(WORK(&card_task)->mode, CARD_GROW);
    WORK(&card_task)->scale_y = 0.96F;
    step();
    CHECK_FLOAT(WORK(&card_task)->scale_y, 1.0F);
    CHECK_INT(WORK(&card_task)->mode, CARD_HOLD);
}

TEST(the_card_holds_for_its_timer_then_fades_and_dies)
{
    Float alpha = 1.0F;
    int fades = 0;
    int i;

    make_card();
    WORK(&card_task)->mode = CARD_HOLD;
    WORK(&card_task)->scale_x = WORK(&card_task)->scale_y = 1.0F;
    WORK(&card_task)->alpha = 1.0F;
    for (i = 0; i < 119; i++) {
        step();
        CHECK_INT(WORK(&card_task)->mode, CARD_HOLD);
    }
    CHECK_INT(WORK(&card_task)->timer, 1);
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_FADE);
    CHECK_INT(sprites, 120);
    while (alpha > 0.0F) {
        alpha -= 0.025F;
        fades++;
    }
    for (i = 1; i < fades; i++) {
        step();
        CHECK_INT(kills, 0);
        CHECK_FLOAT(materials[material_count - 2].a,
                    WORK(&card_task)->alpha);
    }
    CHECK(fades >= 40 && fades <= 41);
    sprites = 0;
    step();
    CHECK_INT(kills, 1);
    CHECK_INT(sprites, 0);
}

TEST(a_hold_from_0_wraps_round)
{
    make_card();
    WORK(&card_task)->mode = CARD_HOLD;
    WORK(&card_task)->timer = 0;
    step();
    CHECK_INT(WORK(&card_task)->timer, 0xffff);
    CHECK_INT(WORK(&card_task)->mode, CARD_HOLD);
}

TEST(a_fade_to_exactly_0_dies)
{
    make_card();
    WORK(&card_task)->mode = CARD_FADE;
    WORK(&card_task)->alpha = 0.025F;
    step();
    CHECK_INT(kills, 1);
}

TEST(a_hidden_hud_stops_the_card)
{
    make_card();
    hud_hidden = -1;
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_INIT);
    CHECK_INT(sprites, 0);
    hud_hidden = 0;
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_WIDEN);
    CHECK_INT(sprites, 1);
    hud_hidden = 1;
    step();
    CHECK_INT(sprites, 2);
}

TEST(an_unknown_card_mode_only_draws)
{
    make_card();
    WORK(&card_task)->mode = 7;
    WORK(&card_task)->scale_x = 0.25F;
    WORK(&card_task)->alpha = 0.5F;
    step();
    CHECK_INT(WORK(&card_task)->mode, 7);
    CHECK_INT(sprites, 1);
    CHECK_FLOAT(sprite_seen.sx, 0.25F);
    CHECK_FLOAT(materials[0].a, 0.5F);
}

/* ---- the press start ------------------------------------------------------------- */

TEST(the_press_start_pulses)
{
    struct task task;
    struct task_work work;
    int i;

    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    press_start_step(&task);
    CHECK_INT(WORK(&task)->timer, PRESS_START_TURN);
    CHECK_FLOAT(materials[0].a, WORK(&task)->alpha);
    CHECK_PTR(sprite_seen.tlist, &press_start_texlist);
    CHECK_PTR(sprite_seen.tanim, &press_start_texanim);
    CHECK_PTR(sprite_texlist_set, &press_start_texlist);
    CHECK_FLOAT(sprite_seen.sx, 1.0F);
    CHECK_FLOAT(sprite_seen.sy, 1.0F);
    CHECK_FLOAT(sprite_seen.p.x, 496.0F);
    CHECK_FLOAT(sprite_seen.p.y, 48.0F);
    CHECK_FLOAT(sprite_pri, -1.1F);
    CHECK_INT(sprite_n, 0);
    CHECK_INT(sprite_attr, NJD_SPRITE_COLOR | NJD_SPRITE_ALPHA);
    CHECK_INT(blend_count, 2);
    CHECK_INT(blend_modes[1][1], NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_FLOAT(materials[0].r, 1.0F);
    CHECK_FLOAT(materials[0].g, 1.0F);
    CHECK_FLOAT(materials[0].b, 1.0F);
    CHECK_FLOAT(materials[1].a, 0.0F);
    CHECK_FLOAT(materials[1].r, 0.0F);
    CHECK_FLOAT(materials[1].g, 0.0F);
    CHECK_FLOAT(materials[1].b, 0.0F);
    CHECK_INT(sprite_material, 1);
    /* the angle turns a sixty-fourth a step: up to full in 16 steps, down
     * to none at 48, and back to half at 64, where it wraps */
    CHECK_INT(WORK(&task)->timer, 1024);
    CHECK(WORK(&task)->alpha > 0.5F && WORK(&task)->alpha < 0.6F);
    for (i = 1; i < 16; i++) {
        press_start_step(&task);
    }
    CHECK(fabsf(WORK(&task)->alpha - 1.0F) < 0.001F);
    for (i = 16; i < 48; i++) {
        press_start_step(&task);
    }
    CHECK(WORK(&task)->alpha < 0.001F);
    for (i = 48; i < 64; i++) {
        press_start_step(&task);
    }
    CHECK_INT(WORK(&task)->timer, 0);
    CHECK(fabsf(WORK(&task)->alpha - 0.5F) < 0.001F);
    CHECK_INT(sprites, 64);
    press_start_destroy(&task);
    CHECK_PTR(released, &press_start_texlist);
}

/* ---- the pause menu ------------------------------------------------------------- */

#ifdef SA_US
#define TILE_DRAWS 1 /* a tile, with no shadow */
#else
#define TILE_DRAWS 2 /* a tile, then its shadow */
#endif
#define BACK_DRAWS (BACK_ROWS * BACK_COLUMNS * TILE_DRAWS)

static Uint32 bits(NJS_BGRA color)
{
    return *(Uint32 *)&color;
}

/* the back's color share of the way down it */
static Uint32 back_color(Float share)
{
    NJS_BGRA color;

    color.a = pause_back_colors[0].a +
              ((pause_back_colors[1].a - pause_back_colors[0].a) * share);
    color.r = pause_back_colors[0].r +
              ((pause_back_colors[1].r - pause_back_colors[0].r) * share);
    color.g = pause_back_colors[0].g +
              ((pause_back_colors[1].g - pause_back_colors[0].g) * share);
    color.b = pause_back_colors[0].b +
              ((pause_back_colors[1].b - pause_back_colors[0].b) * share);
    return bits(color);
}

/* check d is part's sprite around (x, y, z) at scale (sx, sy), with its
 * top corners in top and its bottom ones in bottom */
static void check_sprite(const struct drawn *d, enum pause_part part, Float x,
                         Float y, Float z, Float sx, Float sy, Uint32 top,
                         Uint32 bottom)
{
    Float w = pause_sprites[part].half_w * sx;
    Float h = pause_sprites[part].half_h * sy;

    CHECK_INT(d->count, 4);
    CHECK_INT(d->flag, 1);
    CHECK_INT(d->tex, pause_sprites[part].texture);
    CHECK_FLOAT(d->vtx[0].x, x - w);
    CHECK_FLOAT(d->vtx[0].y, y - h);
    CHECK_FLOAT(d->vtx[1].x, x - w);
    CHECK_FLOAT(d->vtx[1].y, y + h);
    CHECK_FLOAT(d->vtx[2].x, x + w);
    CHECK_FLOAT(d->vtx[2].y, y - h);
    CHECK_FLOAT(d->vtx[3].x, x + w);
    CHECK_FLOAT(d->vtx[3].y, y + h);
    CHECK_FLOAT(d->vtx[0].u, 0.0F);
    CHECK_FLOAT(d->vtx[0].v, 0.0F);
    CHECK_FLOAT(d->vtx[1].u, 0.0F);
    CHECK_FLOAT(d->vtx[1].v, 1.0F);
    CHECK_FLOAT(d->vtx[2].u, 1.0F);
    CHECK_FLOAT(d->vtx[2].v, 0.0F);
    CHECK_FLOAT(d->vtx[3].u, 1.0F);
    CHECK_FLOAT(d->vtx[3].v, 1.0F);
    CHECK_FLOAT(d->vtx[0].z, z);
    CHECK_FLOAT(d->vtx[1].z, z);
    CHECK_FLOAT(d->vtx[2].z, z);
    CHECK_FLOAT(d->vtx[3].z, z);
    CHECK_INT(d->vtx[0].col, top);
    CHECK_INT(d->vtx[1].col, bottom);
    CHECK_INT(d->vtx[2].col, top);
    CHECK_INT(d->vtx[3].col, bottom);
}

static void check_white(const struct drawn *d, enum pause_part part, Float x,
                        Float y, Float z, Float sx, Float sy)
{
    check_sprite(d, part, x, y, z, sx, sy, pause_sprites[part].col[0],
                 pause_sprites[part].col[1]);
}

/* the back's two colors, which the host's stubbed data leaves at 0: apart
 * in every channel, so each row's share shows */
static void back_colors_set(void)
{
    pause_back_colors[0].a = 0x40;
    pause_back_colors[0].r = 0x10;
    pause_back_colors[0].g = 0xc0;
    pause_back_colors[0].b = 0x22;
    pause_back_colors[1].a = 0xf0;
    pause_back_colors[1].r = 0xd0;
    pause_back_colors[1].g = 0x08;
    pause_back_colors[1].b = 0x9a;
}

TEST(the_back_is_16_by_12_tiles_in_its_rows_colors)
{
    int row;
    int column;

    back_colors_set();
    pause_draw_no_choices();
    CHECK_INT(drawn_count, BACK_DRAWS + 1);
    for (row = 0; row < BACK_ROWS; row++) {
        Uint32 top = back_color(row * (1.0F / BACK_ROWS));
        Uint32 bottom = back_color((row + 1) * (1.0F / BACK_ROWS));

        for (column = 0; column < BACK_COLUMNS; column++) {
            const struct drawn *d =
                &drawn[((row * BACK_COLUMNS) + column) * TILE_DRAWS];
            Float x = ((column - 8) * 16) + 320;
            Float y = ((row - 6) * 16) + 240;
            Bool left = column == 0;
            Bool right = column == BACK_COLUMNS - 1;
            Bool up = row == 0;
            Bool down = row == BACK_ROWS - 1;

            if ((left || right) && (up || down)) {
                /* a corner faces its corner: flipped, with its colors
                 * swapped when flipped upside down */
                check_sprite(d, PART_CORNER, x, y, 10.0F, right ? -1.0F : 1.0F,
                             down ? -1.0F : 1.0F, down ? bottom : top,
                             down ? top : bottom);
            } else {
                check_sprite(d, PART_MIDDLE, x, y, 10.0F, 1.0F, 1.0F, top,
                             bottom);
            }
#ifndef SA_US
            /* the shadow, down and right, and behind */
            {
                Float sx = right && (up || down) ? -1.0F : 1.0F;
                Float sy = down && (left || right) ? -1.0F : 1.0F;

                check_sprite(d + 1, PART_CORNER_SHADOW, x + 8.0F, y + 8.0F,
                             9.0F, sx, sy, 0xa0000000, 0xa0000000);
            }
#endif
        }
    }
}

TEST(the_back_runs_from_the_first_color_to_the_second)
{
    back_colors_set();
    pause_draw_no_choices();
    CHECK_INT(drawn[TILE_DRAWS].vtx[0].col, bits(pause_back_colors[0]));
    CHECK_INT(drawn[BACK_DRAWS - (2 * TILE_DRAWS)].vtx[1].col,
              bits(pause_back_colors[1]));
    /* the corner tiles keep the last colors they were given */
    CHECK_INT(pause_sprites[PART_CORNER].col[0], bits(pause_back_colors[1]));
    CHECK_INT(pause_sprites[PART_MIDDLE].col[1], bits(pause_back_colors[1]));
#ifndef SA_US
    CHECK_INT(pause_sprites[PART_SIDE_SHADOW].col[0], 0xa0000000);
    CHECK_INT(pause_sprites[PART_CORNER_SHADOW].col[3], 0xa0000000);
#endif
}

TEST(the_banner_is_white_above_the_back)
{
    pause_draw_no_choices();
    check_white(&drawn[BACK_DRAWS], PART_BANNER, 312.0F, 144.0F, 11.0F, 1.0F,
                1.0F);
    CHECK_INT(drawn[BACK_DRAWS].material, 1);
    CHECK_FLOAT(materials[0].a, 1.0F);
    CHECK_FLOAT(materials[0].r, 1.0F);
    CHECK_FLOAT(materials[0].g, 1.0F);
    CHECK_FLOAT(materials[0].b, 1.0F);
    /* then the material is cleared */
    CHECK_INT(material_count, 2);
    CHECK_FLOAT(materials[1].a, 0.0F);
    CHECK_FLOAT(materials[1].r, 0.0F);
    CHECK_FLOAT(materials[1].g, 0.0F);
    CHECK_FLOAT(materials[1].b, 0.0F);
    CHECK_PTR(texlist_now, &pause_texlist);
    CHECK_INT(blend_count, 2);
    CHECK_INT(blend_modes[0][0], NJD_SOURCE_COLOR);
    CHECK_INT(blend_modes[0][1], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blend_modes[1][0], NJD_DESTINATION_COLOR);
    CHECK_INT(blend_modes[1][1], NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(drawn[0].material, 0);
}

/* check the choice drawn from d on, y below the middle, and return the
 * draws it took */
static int check_choice(const struct drawn *d, enum pause_part word, Float y,
                        Bool chosen)
{
    Float plate_x = chosen ? 1.5F : 1.25F;
    Float plate_y = chosen ? 1.5F : 1.0F;
    Float word_scale = chosen ? 1.5F : 1.0F;

    check_white(&d[0], PART_SHADOW, 320.0F, y + 248.0F, 12.0F, plate_x,
                plate_y);
    check_white(&d[1], PART_PLATE, 312.0F, y + 240.0F, 13.0F, plate_x,
                plate_y);
    check_white(&d[2], word, 312.0F, y + 242.0F, 14.0F, word_scale,
                word_scale);
    if (chosen) {
        check_white(&d[3], PART_FRAME, 312.0F, y + 240.0F, 15.0F, 1.5F, 1.5F);
        return 4;
    }
    return 3;
}

#ifdef SA_US
#define WORD_CONTINUE (us_language_8c754bfc == 0 ? PART_CONTINUE : PART_CONTINUE_E)
#define WORD_RESTART (us_language_8c754bfc == 0 ? PART_RESTART : PART_RESTART_E)
#define WORD_QUIT (us_language_8c754bfc == 0 ? PART_QUIT : PART_QUIT_E)
#else
#define WORD_CONTINUE PART_CONTINUE
#define WORD_RESTART PART_RESTART
#define WORD_QUIT PART_QUIT
#endif

static void check_pause(enum pause_choice choice)
{
    struct drawn *d = &drawn[BACK_DRAWS + 1];

    drawn_count = 0;
    material_count = 0;
    pause_draw(choice);
    d += check_choice(d, WORD_CONTINUE, -48.0F, choice == PAUSE_CONTINUE);
    d += check_choice(d, WORD_RESTART, 0.0F, choice == PAUSE_RESTART);
    d += check_choice(d, WORD_QUIT, 48.0F, choice == PAUSE_QUIT);
    CHECK_INT(drawn_count, d - drawn);
    /* each choice sets white, and the draw ends with the material clear */
    CHECK_INT(material_count, 5);
    CHECK_FLOAT(materials[1].a, 1.0F);
    CHECK_FLOAT(materials[3].b, 1.0F);
    CHECK_FLOAT(materials[4].a, 0.0F);
    CHECK_FLOAT(materials[4].r, 0.0F);
    CHECK_FLOAT(materials[4].g, 0.0F);
    CHECK_FLOAT(materials[4].b, 0.0F);
    CHECK_PTR(texlist_now, &pause_texlist);
}

TEST(the_pause_menu_frames_the_choice_under_the_cursor)
{
    check_pause(PAUSE_CONTINUE);
    check_pause(PAUSE_RESTART);
    check_pause(PAUSE_QUIT);
    /* none for no choice */
    check_pause(PAUSE_CHOICES);
    CHECK_INT(drawn_count, BACK_DRAWS + 1 + 9);
}

static void check_no_restart(int choice)
{
    struct drawn *d = &drawn[BACK_DRAWS + 1];

    drawn_count = 0;
    material_count = 0;
    blend_count = 0;
    pause_draw_no_restart(choice);
    d += check_choice(d, WORD_CONTINUE, -32.0F, choice == 0);
    d += check_choice(d, WORD_QUIT, 32.0F, choice == 1);
    CHECK_INT(drawn_count, d - drawn);
    CHECK_INT(material_count, 4);
    CHECK_FLOAT(materials[3].a, 0.0F);
    CHECK_INT(blend_count, 2);
    CHECK_PTR(texlist_now, &pause_texlist);
}

TEST(the_pause_menu_without_restart_has_two_choices)
{
    check_no_restart(0);
    check_no_restart(1);
    check_no_restart(2);
    check_no_restart(-1);
}

TEST(a_choice_pushed_moves_toward_its_shadow)
{
    pause_draw_choice(PART_QUIT, 10, FALSE, 3.0F);
    check_white(&drawn[0], PART_SHADOW, 320.0F, 258.0F, 12.0F, 1.25F, 1.0F);
    check_white(&drawn[1], PART_PLATE, 315.0F, 253.0F, 13.0F, 1.25F, 1.0F);
    check_white(&drawn[2], PART_QUIT, 315.0F, 255.0F, 14.0F, 1.0F, 1.0F);
    pause_draw_choice(PART_QUIT, 10, TRUE, 3.0F);
    check_white(&drawn[6], PART_FRAME, 315.0F, 253.0F, 15.0F, 1.5F, 1.5F);
}

TEST(the_sprite_table)
{
    CHECK_INT(pause_sprites[PART_PLATE].half_w, 64);
    CHECK_INT(pause_sprites[PART_PLATE].half_h, 16);
    CHECK_INT(pause_sprites[PART_BANNER].half_w, 128);
    CHECK_INT(pause_sprites[PART_BANNER].half_h, 32);
    CHECK_INT(pause_sprites[PART_CORNER].half_w, 8);
    CHECK_INT(pause_sprites[PART_FRAME].col[0], 0xffec9800);
    CHECK_INT(pause_sprites[PART_FRAME].col[1], 0xffffeb00);
#ifdef SA_US
    CHECK_INT(pause_sprites[PART_CONTINUE_E].texture, 0x989748);
    CHECK_INT(pause_sprites[PART_RESTART_E].texture, 0x989749);
    CHECK_INT(pause_sprites[PART_QUIT_E].texture, 0x98974a);
#endif
}

TEST(the_stage_clear_does_nothing)
{
    overlay_stage_clear();
    CHECK_INT(drawn_count + sprites + material_count, 0);
}

#ifdef SA_US
/* ---- the US release ------------------------------------------------------------ */

/* @bug the card writes the language's letter into its name, which is a
 * string literal. on the Dreamcast that is RAM, but on the PC it lies in
 * read-only memory, and the write faults: a card in any language but
 * Japanese crashes. nothing in the port sets the language yet, so the crash
 * waits. the tests give the names writable copies */
static char names[CARD_COUNT][32];

static void writable_names(void)
{
    int i;

    for (i = 0; i < CARD_COUNT; i++) {
        strcpy(names[i], mission_card_textures[i].filename);
        mission_card_textures[i].filename = names[i];
    }
}

TEST(us_a_card_in_another_language_swaps_its_last_letter)
{
    static const char letters[] = "jefsg";
    int language;

    writable_names();

    at(STAGE_BEACH, CHARACTER_SONIC);
    win(FALSE, FALSE, FALSE);
    for (language = 1; language < 5; language++) {
        char name[32];

        us_language_8c754bfc = language;
        mission_card_create();
        CHECK_PTR(mission_card_texlist.textures,
                  &mission_card_textures[CARD_S_TAILS]);
        strcpy(name, "mission_s_tails_");
        name[16] = letters[language];
        name[17] = '\0';
        CHECK_STR(mission_card_texlist.textures->filename, name);
    }
    /* the score card too */
    us_language_8c754bfc = 3;
    at(STAGE_WINDY, CHARACTER_E102);
    win(FALSE, TRUE, FALSE);
    mission_card_create_score();
    CHECK_STR(mission_card_texlist.textures->filename, "mission_g_win_s");
    /* Japanese takes the Japanese texture, and leaves the name */
    us_language_8c754bfc = 0;
    mission_card_create_score();
    CHECK_PTR(mission_card_texlist.textures,
              &mission_card_textures_jp[CARD_G_AWIN]);
    CHECK_STR(mission_card_textures[CARD_G_AWIN].filename, "mission_g_win_s");
}

TEST(us_a_language_past_the_letters_cuts_the_name)
{
    writable_names();
    at(STAGE_BEACH, CHARACTER_SONIC);
    win(FALSE, FALSE, FALSE);
    /* the letters' end, written over the last letter, then each card eats
     * one letter more */
    us_language_8c754bfc = 5;
    mission_card_create();
    CHECK_STR(mission_card_texlist.textures->filename, "mission_s_tails_");
    mission_card_create();
    CHECK_STR(mission_card_texlist.textures->filename, "mission_s_tails");
    us_language_8c754bfc = 2;
    mission_card_create();
    CHECK_STR(mission_card_texlist.textures->filename, "mission_s_tailf");
}

TEST(us_a_card_is_not_drawn_on_a_skipped_frame)
{
    make_card();
    frame_step = 1;
    step();
    CHECK_INT(WORK(&card_task)->mode, CARD_WIDEN);
    CHECK_INT(sprites, 0);
    CHECK_INT(material_count, 0);
    frame_step = 0;
    step();
    CHECK_INT(sprites, 1);
}

TEST(us_the_press_start_skips_a_skipped_frame)
{
    struct task task;
    struct task_work work;

    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    frame_step = 2;
    press_start_step(&task);
    CHECK_INT(WORK(&task)->timer, 0);
    CHECK_INT(sprites, 0);
}

TEST(us_the_pause_words_follow_the_language)
{
    us_language_8c754bfc = 1;
    check_pause(PAUSE_RESTART);
    check_no_restart(1);
    us_language_8c754bfc = 0;
    check_pause(PAUSE_RESTART);
    check_no_restart(0);
}
#endif
