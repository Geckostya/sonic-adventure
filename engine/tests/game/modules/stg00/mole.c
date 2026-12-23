/* modules/stg00/mole.c: the Hedgehog Hammer's machine as a stage of its own:
 * the round, the board, the score screen and the game over's choice */
#include "check.h"

#include "stg00/mole.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/stg00/mole_cases.h"

static int score_added, polygons;
static struct {
    Float x, y, depth;
    int texture;
    NJS_COLOR color;
} polygon[16];
static int texture;

void score_add(int points)
{
    score_added += points;
}

void pause_disable(void)
{
    pauses++;
}

void pad_disable_player(Uint8 player)
{
    say("pad off %d;", player);
}

void stream_destroy(void)
{
    say("silence;");
}

void stream_reset(void)
{
    say("reset;");
}

void stream_request_interlude(int music)
{
    CHECK_INT(music, MUSIC_CONTINUE);
    say("music;");
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &game_over_texlist);
    say("load %s;", name);
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    CHECK_INT(a, 0xff000000);
    CHECK_INT(b, 0xff000000);
    CHECK_INT(c, 0xff000000);
    say("black;");
}

void game_over_end(void)
{
    say("over;");
}

void stage_restart(void)
{
    say("restart;");
}

void stage_end(Sint16 end)
{
    CHECK_INT(end, STAGE_END_CLEAR);
    say("clear;");
}

Sint32 njSetTextureNum(Uint32 n)
{
    texture = (int)n;
    return 1;
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 4);
    CHECK(attr & NJD_FILL);
    CHECK(polygons < 16);
    polygon[polygons].x = p->p[0].x;
    polygon[polygons].y = p->p[2].y;
    polygon[polygons].depth = pri;
    polygon[polygons].texture = attr & NJD_USE_TEXTURE ? texture : -1;
    polygon[polygons].color = p->col[0];
    polygons++;
}

static void begin_end(int score)
{
    begin();
    body->mode = MOLE_END;
    game->score = score;
    game->end_step = END_GAME_OVER;
}

static void begin_results(int result)
{
    begin();
    body->mode = MOLE_RESULTS;
    game->result = (Sint8)result;
    game->message = MESSAGE_NONE;
    pad_press_live[0] = 0;
    mole_choice = CHOICE_CONTINUE;
    mole_game_over_phase = 0;
    polygons = score_added = pauses = 0;
}

TEST(a_round_no_better_than_the_best_shows_game_over)
{
    int i;

    begin_end(2000);
    game->scroll = 4.0F;
    mole_end(mole, body);
    CHECK_INT(game->message, MESSAGE_GAME_OVER);
    CHECK_FLOAT(game->scroll, 0.0F);
    for (i = 0; i < 300; i++) {
        CHECK_INT(game->message, MESSAGE_GAME_OVER);
        mole_end(mole, body);
    }
    for (i = 0; i < 3; i++) {
        mole_end(mole, body);
        CHECK_INT(game->message, MESSAGE_NONE);
        CHECK_INT(body->mode, MOLE_END);
    }
    mole_end(mole, body);
    CHECK_INT(body->mode, MOLE_RESULTS);
    CHECK_INT(game->result, RESULT_SCORE);
    CHECK_INT(mole_best, 2000);
}

TEST(a_better_round_shows_a_high_score_and_keeps_it)
{
    int i;

    begin_end(2001);
    for (i = 0; i < 3; i++) {
        mole_end(mole, body);
        CHECK_INT(game->message, MESSAGE_NONE);
    }
    mole_end(mole, body);
    CHECK_INT(game->message, MESSAGE_HISCORE);
    CHECK_INT(mole_best, 2001);
    for (i = 0; i < 300; i++) {
        mole_end(mole, body);
    }
    mole_end(mole, body);
    CHECK_INT(body->mode, MOLE_RESULTS);
}

TEST(the_results_tally_load_and_offer_the_choice)
{
    int i, before;

    begin_results(RESULT_SCORE);
    game->score = 1200;
    before = made;
    mole->step(mole);
    CHECK_INT(made, before + 1);
    CHECK_PTR(children[before].task.step, score_step);
    CHECK_INT(score_added, 1200);
    CHECK_INT(saves[save_slot].mole_scores.score[0], 1200);
    CHECK_INT(pauses, 1);
    mole->step(mole);
    CHECK_INT(game->result, RESULT_TALLY);
    CHECK_LOG("");
    mole_score_done();
    mole_choice = CHOICE_QUIT;
    mole->step(mole);
    CHECK_INT(game->result, RESULT_LOAD);
    CHECK_INT(mole_choice, CHOICE_CONTINUE);
    CHECK_LOG("pad off 0;silence;load GAMEOVER;black;");
    for (i = 0; i < 3; i++) {
        mole->step(mole);
        CHECK_LOG("");
    }
    mole->step(mole);
    CHECK_LOG("reset;music;");
    CHECK_INT(game->result, RESULT_CHOOSE);
    CHECK_INT(polygons, 0);
    mole->step(mole);
    CHECK_INT(polygons, 9);
    CHECK_INT(pauses, 8);
}

TEST(left_and_right_move_the_choice_and_a_takes_it)
{
    static const struct {
        int press, before, after;
        const char *log;
    } cases[] = {
        {PDD_DGT_KL, 0, 0, ""},
        {PDD_DGT_KL, 1, 0, "sound 1;"},
        {PDD_DGT_KR, 0, 1, "sound 1;"},
        {PDD_DGT_KR, 1, 1, ""},
        {PDD_DGT_KL | PDD_DGT_KR, 1, 0, "sound 1;"},
        {PDD_DGT_KL | PDD_DGT_KR, 0, 1, "sound 1;"},
        {PDD_DGT_TA, 0, 0, "over;sound 2;restart;over;"},
        {PDD_DGT_TA, 1, 1, "over;sound 2;clear;over;"},
        {PDD_DGT_TB, 1, 1, ""},
    };
    int i;

    for (i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        begin_results(RESULT_CHOOSE);
        mole_choice = cases[i].before;
        pad_press_live[0] = cases[i].press;
        mole_results(mole, body);
        CHECK_INT(mole_choice, cases[i].after);
        CHECK_LOG(cases[i].log);
        CHECK_INT(game->result,
                  cases[i].press == PDD_DGT_TA ? RESULT_BLACK : RESULT_CHOOSE);
        CHECK_INT(polygons, cases[i].press == PDD_DGT_TA ? 1 : 9);
    }
}

TEST(once_chosen_the_screen_stays_black)
{
    begin_results(RESULT_BLACK);
    mole_results(mole, body);
    CHECK_INT(polygons, 1);
    CHECK_INT(polygon[0].color.argb.a, 255);
    CHECK_INT(polygon[0].color.argb.r, 0);
    CHECK_FLOAT(polygon[0].depth, -0.1F);
    CHECK_FLOAT(polygon[0].y, 480.0F);
    CHECK_INT(polygon[0].texture, -1);
}

TEST(the_game_over_screen_glows_behind_the_choice)
{
    int choice;

    for (choice = 0; choice <= 1; choice++) {
        int chosen = 7 + choice, other = 8 - choice;

        begin_results(RESULT_CHOOSE);
        mole_game_over_phase = 64; /* half the way up */
        mole_draw_game_over(choice);
        CHECK_INT(mole_game_over_phase, 68);
        CHECK_INT(polygons, 9);
        CHECK_INT(polygon[0].texture, -1);
        CHECK_INT(polygon[1].texture, GAME_OVER_BANNER);
        CHECK_INT(polygon[1].color.argb.r, 255);
        CHECK_INT(polygon[2].texture, GAME_OVER_CONTINUE);
        CHECK_FLOAT(polygon[2].x, 160.0F);
        CHECK_INT(polygon[3].texture, GAME_OVER_BACK);
        CHECK_INT(polygon[4].texture, GAME_OVER_QUIT);
        CHECK_FLOAT(polygon[4].x, 352.0F);
        CHECK_INT(polygon[5].texture, GAME_OVER_BACK);
        CHECK_INT(polygon[6].texture, GAME_OVER_CURSOR);
        CHECK_FLOAT(polygon[6].x, choice ? 352.0F : 160.0F);
        CHECK_FLOAT(polygon[6].y, 416.0F);
        CHECK_INT(polygon[6].color.argb.r, 245);
        CHECK_INT(polygon[6].color.argb.g, 193);
        CHECK_INT(polygon[6].color.argb.b, 0);
        CHECK_INT(polygon[7].texture, GAME_OVER_FRAME);
        CHECK_FLOAT(polygon[7].x, 160.0F);
        CHECK_FLOAT(polygon[8].x, 352.0F);
        CHECK_INT(polygon[chosen].color.argb.r, 127);
        CHECK_INT(polygon[chosen].color.argb.b, 127);
        CHECK_INT(polygon[other].color.argb.r, 0);
        CHECK_INT(polygon[other].color.argb.b, 255);
    }
}

TEST(the_glow_rises_and_falls_as_its_phase_wraps)
{
    static const struct {
        int phase, next, green;
    } cases[] = {
        {0, 4, 152}, {124, -128, 232}, {-128, -124, 235}, {-4, 0, 154}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_results(RESULT_CHOOSE);
        mole_game_over_phase = (Sint8)cases[i].phase;
        mole_draw_game_over(0);
        CHECK_INT(mole_game_over_phase, cases[i].next);
        CHECK_INT(polygon[6].color.argb.g, cases[i].green);
    }
}
