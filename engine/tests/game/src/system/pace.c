/* the port's end of each frame, src/system/pace.c: the mode it asks the
 * engine for, the window an attract demo or a recording keeps at 4:3, when
 * it asks 60 fps, what it measures, and the order of the frame's last
 * calls */
#include "check.h"

#include <string.h>

#include "system/pace.c"

/* ---- collaborators: each records its turn in calls ---------------------- */

static char calls[1024];

static void called(const char *name)
{
    strcat(calls, name);
    strcat(calls, " ");
}

int port_toggles[TOGGLES];
int frame_interval = 2;
int frame_step_count = 2;
Bool demo_playing;
Bool recording_on;
Sint16 stage_current = 1;
static Bool in_play = TRUE;
Uint32 _nj_wait_vsync_out_;
static Uint32 idle;
static sa_result mode_result = SA_OK;
static sa_mode asked_mode;
static int engine_rate = -1; /* the rate the engine applies: -1 as asked */
static Uint32 window_asked = 99;
static Uint32 overlay_wait;
static Uint32 overlay_busy;
static int overlay_late;
static Int split_at_overlay = -1;
static Float aspect_at_wide_apply;
static int present_late;

Bool stage_in_play(void)
{
    return in_play;
}

sa_result sa_present_window(sa_engine *engine, uint32_t aspect)
{
    CHECK_PTR(engine, SA_DC_ENGINE);
    called("window");
    window_asked = aspect;
    return SA_OK;
}

sa_result sa_present_mode(sa_engine *engine, const sa_mode *asked,
                          sa_mode *applied)
{
    CHECK_PTR(engine, SA_DC_ENGINE);
    called("mode");
    asked_mode = *asked;
    *applied = *asked;
    if (engine_rate >= 0) {
        applied->rate = (uint8_t)engine_rate;
    }
    return mode_result;
}

Uint32 present_idle(void)
{
    called("idle");
    return idle;
}

void overlay_end(Uint32 wait, Uint32 busy, int late)
{
    called("overlay");
    overlay_wait = wait;
    overlay_busy = busy;
    overlay_late = late;
    split_at_overlay = port_split_wanted;
}

void skip_frame(void)
{
    called("skip");
}

void port_curtain_advance(void)
{
    called("curtain");
}

void wide_end(void)
{
    called("wide_end");
}

void present_end(int late)
{
    called("present");
    present_late = late;
}

void wide_apply(void)
{
    called("wide_apply");
    aspect_at_wide_apply = port_view_aspect;
}

/* ---- cases -------------------------------------------------------------- */

TEST(plain_frame_asks_4_3_at_30)
{
    frame_end(2, 0);
    CHECK_INT(asked_mode.aspect, SA_ASPECT_4_3);
    CHECK_INT(asked_mode.rate, 30);
    CHECK_INT(asked_mode.held, 0);
    CHECK_INT(asked_mode.reserved, 0);
    CHECK_INT(window_asked, SA_ASPECT_4_3);
    CHECK_INT(port_split_wanted, FALSE);
    CHECK_FLOAT(port_view_aspect, 1.0F);
}

TEST(calls_run_in_order)
{
    frame_end(2, 1);
    CHECK_STR(calls, "window mode idle overlay skip curtain wide_end present "
                     "wide_apply ");
    CHECK_INT(present_late, 1);
}

TEST(overlay_measures_busy_less_vsync_wait_and_idle)
{
    _nj_wait_vsync_out_ = 3;
    idle = 4;
    frame_end(20, 5);
    CHECK_INT(overlay_wait, 20);
    CHECK_INT(overlay_busy, 13);
    CHECK_INT(overlay_late, 5);
    /* unsigned: a wait shorter than the rest wraps */
    frame_end(2, 0);
    CHECK_INT(overlay_busy, (Uint32)(2 - 3 - 4));
}

TEST(wide_toggle_asks_16_9_and_widens_the_view)
{
    port_toggles[TOGGLE_WIDE] = 1;
    frame_end(2, 0);
    CHECK_INT(asked_mode.aspect, SA_ASPECT_16_9);
    CHECK_INT(window_asked, SA_ASPECT_16_9);
    CHECK_FLOAT(port_view_aspect, WIDE_ASPECT);
    /* wide_apply reads the frame's new aspect */
    CHECK_FLOAT(aspect_at_wide_apply, WIDE_ASPECT);
}

TEST(demo_or_recording_keeps_the_window_4_3)
{
    port_toggles[TOGGLE_WIDE] = 1;
    demo_playing = TRUE;
    frame_end(2, 0);
    /* the picture still asks 16:9, the window doesn't */
    CHECK_INT(asked_mode.aspect, SA_ASPECT_16_9);
    CHECK_INT(window_asked, SA_ASPECT_4_3);
    CHECK_FLOAT(port_view_aspect, 1.0F);
    demo_playing = FALSE;
    recording_on = TRUE;
    frame_end(2, 0);
    CHECK_INT(window_asked, SA_ASPECT_4_3);
    recording_on = FALSE;
    frame_end(2, 0);
    CHECK_INT(window_asked, SA_ASPECT_16_9);
}

TEST(fast_toggle_asks_60_where_frames_may_split)
{
    port_toggles[TOGGLE_FAST] = 1;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 60);
    CHECK_INT(port_split_wanted, TRUE);
    /* overlay_end sees the last frame's wish, set only after it */
    CHECK_INT(split_at_overlay, FALSE);
    frame_end(2, 0);
    CHECK_INT(split_at_overlay, TRUE);
}

TEST(fast_toggle_needs_play_and_a_30_fps_frame_of_two_steps)
{
    port_toggles[TOGGLE_FAST] = 1;
    in_play = FALSE;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 30);
    in_play = TRUE;
    frame_interval = 1;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 30);
    frame_interval = 2;
    frame_step_count = 1;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 30);
    frame_step_count = 3;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 30);
    frame_step_count = 2;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 60);
}

TEST(fast_toggle_stages_below_cart_and_sand_hill)
{
    static const struct {
        Sint16 stage;
        int rate;
    } stages[] = {
        {0, 60},
        {STAGE_CART - 1, 60},
        {STAGE_CART, 30},
        {STAGE_CART + 1, 30},
        {STAGE_SUNABOARD - 1, 30},
        {STAGE_SUNABOARD, 60},
        {STAGE_SUNABOARD + 1, 30},
    };
    int i;

    port_toggles[TOGGLE_FAST] = 1;
    for (i = 0; i < (int)(sizeof stages / sizeof stages[0]); i++) {
        stage_current = stages[i].stage;
        frame_end(2, 0);
        CHECK_INT(asked_mode.rate, stages[i].rate);
    }
}

TEST(split_wanted_only_where_the_engine_applies_60)
{
    port_toggles[TOGGLE_FAST] = 1;
    /* held at 30 */
    engine_rate = 30;
    frame_end(2, 0);
    CHECK_INT(port_split_wanted, FALSE);
    /* refused */
    engine_rate = -1;
    mode_result = (sa_result)1;
    frame_end(2, 0);
    CHECK_INT(port_split_wanted, FALSE);
    mode_result = SA_OK;
    frame_end(2, 0);
    CHECK_INT(port_split_wanted, TRUE);
    /* applied 60 though 30 was asked */
    port_toggles[TOGGLE_FAST] = 0;
    engine_rate = 60;
    frame_end(2, 0);
    CHECK_INT(asked_mode.rate, 30);
    CHECK_INT(port_split_wanted, TRUE);
}

TEST(defaults_before_any_frame)
{
    CHECK_FLOAT(port_view_aspect, 1.0F);
    CHECK_INT(port_split_wanted, 0);
}
