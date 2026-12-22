/* modules/minicart/score.c: the cart race's end and its game over */
#include "check.h"

#include "minicart/score.c"

#include "src/object/objects.h"

static int stage_act = 0x2302;
static int texture;
static struct {
    int texture;
    NJS_POINT2 from, to;
    NJS_COLOR color;
    Float pri;
} quads[8];
static int count;
static int mail_race, mail_frames;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void cart_copy_times(struct save_cart_times *out)
{
    memset(out, 9, sizeof *out);
    out->time[0].minutes = 1;
    out->time[0].seconds = 59;
    out->time[0].frames = 37;
}

Bool save_write_cart_mail(int unused, int race, int frames)
{
    CHECK_INT(unused, 0);
    mail_race = race;
    mail_frames = frames;
    say("mail;");
    return TRUE;
}

void texture_load_pvm(char *name, NJS_TEXLIST *list)
{
    CHECK_PTR(list, &game_over_texlist);
    say("load %s;", name);
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    CHECK_INT((Sint32)(a & b & c), (Sint32)0xff000000);
}

void stream_destroy(void)
{
    say("stop music;");
}

void stream_reset(void)
{
    say("reset music;");
}

void stream_request_interlude(int music)
{
    CHECK_INT(music, MUSIC_CONTINUE);
    say("music;");
}

void stage_restart(void)
{
    say("restart;");
}

void stage_end(Sint16 end)
{
    say("end %d;", end);
}

void game_over_end(void)
{
    say("game over ends;");
}

Sint32 njSetTextureNum(Uint32 n)
{
    texture = n;
    return 0;
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    int i;

    CHECK(count < 8);
    CHECK_INT(n, 4);
    CHECK_INT(p->tex[0].tex.u | p->tex[0].tex.v, 0);
    CHECK_INT(p->tex[2].tex.u & p->tex[2].tex.v, 255);
    for (i = 1; i < 4; i++) {
        CHECK_INT((Sint32)p->col[i].color, (Sint32)p->col[0].color);
    }
    CHECK_FLOAT(p->p[1].x, p->p[2].x);
    CHECK_FLOAT(p->p[1].y, p->p[0].y);
    CHECK_FLOAT(p->p[3].x, p->p[0].x);
    CHECK_FLOAT(p->p[3].y, p->p[2].y);
    quads[count].texture = texture;
    quads[count].from = p->p[0];
    quads[count].to = p->p[2];
    quads[count].color = p->col[0];
    quads[count++].pri = pri;
}

static struct task *task;

static void step(int steps)
{
    while (steps--) {
        count = 0;
        task->step(task);
    }
}

static void begin(void)
{
    world_begin();
    made = 1;
    character = 5;
    memset(&units[1], 0, sizeof units[1]);
    cart_score_start();
    CHECK_INT(cart_race_over, TRUE);
    task = &MADE(0)->task;
    world_log[0] = 0;
}

static void begin_choice(void)
{
    begin();
    step(182);
    cart_score_done();
    step(3);
    world_log[0] = 0;
}

TEST(the_score_screen_waits_three_seconds)
{
    begin();
    step(181);
    CHECK_INT(made, 2);
    cart_score_done(); /* too early, and forgotten */
    step(1);
    CHECK_INT(made, 3);
    CHECK_PTR(MADE(1)->task.step, score_step);
    step(100);
    CHECK_LOG("%s", "");
    CHECK_INT(stub_calls("pause_disable"), 282);
    CHECK_INT(stub_calls("camera_override_high"), 1);
}

TEST(the_mail_goes_and_the_game_over_loads)
{
    begin();
    step(182);
    cart_score_done();
    step(1);
    CHECK_LOG("stop music;load GAMEOVER;mail;");
    CHECK_INT(mail_race, 2 | (5 << 8) | (1 << 16) | (59 << 24));
    CHECK_INT(mail_frames & 0xff, 37);
    step(1);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("reset music;music;");
    CHECK_INT(count, 0);
    step(1);
    CHECK_INT(count, 7);
}

TEST(act_0_sends_no_mail)
{
    stage_act = 0x2300;
    begin();
    step(182);
    cart_score_done();
    step(1);
    CHECK_LOG("stop music;load GAMEOVER;");
}

TEST(left_and_right_choose)
{
    begin_choice();
    pad_press_live[0] = PDD_DGT_KL;
    step(1);
    CHECK_LOG("%s", "");
    pad_press_live[0] = PDD_DGT_KL | PDD_DGT_KR; /* right from the left */
    step(1);
    CHECK_LOG("sound %d;", SE_MOVE);
    CHECK_FLOAT(quads[4].from.x, 352.0F);
    pad_press_live[0] = PDD_DGT_KR;
    step(1);
    CHECK_LOG("%s", "");
    pad_press_live[0] = PDD_DGT_KL | PDD_DGT_KR; /* and left from the right */
    step(1);
    CHECK_LOG("sound %d;", SE_MOVE);
    CHECK_FLOAT(quads[4].from.x, 160.0F);
    pad_press_live[1] = PDD_DGT_TA;
    pad_press_live[0] = 0;
    step(1);
    CHECK_LOG("%s", "");
}

TEST(a_takes_the_choice)
{
    begin_choice();
    pad_press_live[0] = PDD_DGT_TA;
    step(1);
    CHECK_LOG("restart;sound %d;game over ends;", SE_CHOOSE);
    CHECK_INT(count, 0);
    step(5);
    CHECK_LOG("%s", "");
    CHECK_INT(count, 0);
    begin_choice();
    /* moved and taken in one step */
    pad_press_live[0] = PDD_DGT_TA | PDD_DGT_KR;
    step(1);
    CHECK_LOG("sound %d;end %d;sound %d;game over ends;", SE_MOVE,
              STAGE_END_CLEAR, SE_CHOOSE);
}

static void check_quad(int i, int number, Float x, Float y, Float bottom,
                       Float pri)
{
    CHECK_INT(quads[i].texture, number);
    CHECK_FLOAT(quads[i].from.x, x);
    CHECK_FLOAT(quads[i].to.x, x + 128.0F);
    CHECK_FLOAT(quads[i].from.y, y);
    CHECK_FLOAT(quads[i].to.y, bottom);
    CHECK_FLOAT(quads[i].pri, pri);
    CHECK_INT(quads[i].color.argb.a, 255);
}

static void check_color(int i, int r, int g, int b)
{
    CHECK_INT(quads[i].color.argb.r, r);
    CHECK_INT(quads[i].color.argb.g, g);
    CHECK_INT(quads[i].color.argb.b, b);
}

TEST(the_words_their_backs_and_the_glow)
{
    int choice;

    for (choice = 0; choice < 2; choice++) {
        count = 0;
        cart_game_over_phase = 0;
        cart_draw_game_over(choice);
        CHECK_INT(count, 7);
        check_quad(0, GAME_OVER_CONTINUE, 160.0F, 368.0F, 400.0F, -1.0F);
        check_quad(1, GAME_OVER_BACK, 160.0F, 368.0F, 400.0F, -1.02F);
        check_quad(2, GAME_OVER_QUIT, 352.0F, 368.0F, 400.0F, -1.0F);
        check_quad(3, GAME_OVER_BACK, 352.0F, 368.0F, 400.0F, -1.02F);
        check_quad(4, GAME_OVER_CURSOR, choice ? 352.0F : 160.0F, 352.0F,
                   416.0F, -1.01F);
        check_quad(5, GAME_OVER_FRAME, 160.0F, 352.0F, 416.0F, -1.02F);
        check_quad(6, GAME_OVER_FRAME, 352.0F, 352.0F, 416.0F, -1.02F);
        check_color(0, 255, 255, 255);
        check_color(3, 255, 255, 255);
    }
}

TEST(the_glow_pulses)
{
    int i, phase;

    for (i = 0; i < 130; i++) {
        phase = i * 4 % 256;
        if (phase > 128) {
            phase = 256 - phase;
        }
        count = 0;
        cart_draw_game_over(i & 1);
        check_color(4, 236 + (19 * phase / 128), 152 + (83 * phase / 128), 0);
        /* the chosen frame goes from red to blue, and the other is blue */
        CHECK_NEAR(quads[5 + (i & 1)].color.argb.b, 255 * phase / 128, 0.0F);
        CHECK_NEAR(quads[5 + (i & 1)].color.argb.r,
                   (int)(255.0F - (255.0F * phase / 128.0F)), 0.0F);
        check_color(6 - (i & 1), 0, 0, 255);
    }
}
