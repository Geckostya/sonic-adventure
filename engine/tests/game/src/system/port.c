/* the game's side of the port's features, src/system/port.c: 16:9's view x,
 * the black curtain's fade, and the toggles' chord on the first pad */
#include "check.h"

#include "system/port.c"

NJS_SCREEN _nj_screen_;
Bool draw_off;
Float port_view_aspect = 1.0F;

/* the overlay's side of the chord: overlay_page's answers in turn, and
 * each note */
static int pages[8];
static int page_calls;
static int notes[8];
static int note_count;
int overlay_page(void)
{
    return pages[page_calls++ & 7];
}
void overlay_note(int toggle)
{
    notes[note_count++ & 7] = toggle;
}

/* one frame of the pad: what is held now, with press as fresh as the
 * game's pad reader would make it, and the pad as port_chord leaves it */
static Uint32 held_before;
static PDS_PERIPHERAL frame(Uint32 on)
{
    PDS_PERIPHERAL pad = {0};

    pad.on = on;
    pad.press = on & ~held_before;
    pad.l = 255;
    pad.r = 128;
    held_before = on;
    port_chord(&pad);
    return pad;
}

/* ---- port_view_x ---- */

TEST(view_x_at_an_aspect_of_one_is_x_exactly)
{
    /* even where cx + (x - cx) would round */
    _nj_screen_.cx = 320.0F;
    port_view_aspect = 1.0F;
    CHECK_FLOAT(port_view_x(0.1F), 0.1F);
    CHECK_FLOAT(port_view_x(-1e30F), -1e30F);
    CHECK_FLOAT(port_view_x(1e-30F), 1e-30F);
}

TEST(view_x_squeezes_about_the_screen_middle)
{
    _nj_screen_.cx = 320.0F;
    port_view_aspect = 0.75F;
    CHECK_FLOAT(port_view_x(320.0F), 320.0F);
    CHECK_FLOAT(port_view_x(0.0F), 80.0F);
    CHECK_FLOAT(port_view_x(640.0F), 560.0F);
    CHECK_FLOAT(port_view_x(-320.0F), -160.0F);
}

TEST(view_x_follows_the_screen_middle)
{
    _nj_screen_.cx = 100.0F;
    port_view_aspect = 0.5F;
    CHECK_FLOAT(port_view_x(100.0F), 100.0F);
    CHECK_FLOAT(port_view_x(300.0F), 200.0F);
}

TEST(view_x_at_an_aspect_of_zero_collapses_to_the_middle)
{
    _nj_screen_.cx = 320.0F;
    port_view_aspect = 0.0F;
    CHECK_FLOAT(port_view_x(17.0F), 320.0F);
}

/* ---- the curtain ---- */

static int advance(int frames)
{
    while (frames-- > 0) {
        port_curtain_advance();
    }
    return curtain_level;
}

TEST(the_curtain_starts_lifted)
{
    CHECK_INT(port_curtain_level(), 0);
    CHECK_INT(port_curtain_shown(), FALSE);
}

TEST(the_curtain_falls_a_frame_at_a_time_and_stops)
{
    int i;

    port_curtain(TRUE);
    CHECK_INT(curtain_level, 0);
    for (i = 1; i <= CURTAIN_FADE; i++) {
        CHECK_INT(advance(1), i);
    }
    CHECK_INT(advance(5), CURTAIN_FADE);
}

TEST(the_curtain_lifts_a_frame_at_a_time_and_stops_at_zero)
{
    port_curtain(TRUE);
    advance(CURTAIN_FADE);
    port_curtain(FALSE);
    CHECK_INT(advance(1), CURTAIN_FADE - 1);
    CHECK_INT(advance(CURTAIN_FADE - 1), 0);
    CHECK_INT(advance(3), 0);
}

TEST(the_curtain_turns_back_halfway)
{
    port_curtain(TRUE);
    advance(3);
    port_curtain(FALSE);
    CHECK_INT(advance(1), 2);
    port_curtain(TRUE);
    CHECK_INT(advance(1), 3);
}

TEST(under_draw_off_the_curtain_falls_at_once_and_holds)
{
    draw_off = TRUE;
    port_curtain(TRUE);
    CHECK_INT(curtain_level, CURTAIN_FADE);
    /* nothing advances under draw_off, a lift neither */
    port_curtain(FALSE);
    CHECK_INT(advance(4), CURTAIN_FADE);
    draw_off = FALSE;
    CHECK_INT(advance(1), CURTAIN_FADE - 1);
}

TEST(draw_off_is_tested_as_exactly_true)
{
    /* a draw_off of 2 isn't TRUE: the curtain falls frame by frame */
    draw_off = 2;
    port_curtain(TRUE);
    CHECK_INT(curtain_level, 0);
    CHECK_INT(advance(1), 1);
}

TEST(under_draw_off_a_lift_moves_nothing_at_once)
{
    draw_off = TRUE;
    port_curtain(FALSE);
    CHECK_INT(curtain_level, 0);
}

TEST(the_curtain_shows_only_once_a_picture_drew_it_whole)
{
    port_curtain(TRUE);
    advance(CURTAIN_FADE);
    /* faded in, but no overlay has read the level yet */
    CHECK_INT(port_curtain_shown(), FALSE);
    advance(1);
    CHECK_INT(port_curtain_shown(), FALSE);
    /* an overlay draws it whole; the next advance finds it shown */
    CHECK_INT(port_curtain_level(), CURTAIN_FADE);
    CHECK_INT(port_curtain_shown(), FALSE);
    advance(1);
    CHECK_INT(port_curtain_shown(), TRUE);
    /* a frame with no draw shows it no longer */
    advance(1);
    CHECK_INT(port_curtain_shown(), FALSE);
}

TEST(a_draw_of_a_partial_curtain_shows_nothing)
{
    port_curtain(TRUE);
    advance(CURTAIN_FADE - 1);
    CHECK_INT(port_curtain_level(), CURTAIN_FADE - 1);
    advance(1);
    CHECK_INT(port_curtain_shown(), FALSE);
}

TEST(draw_off_keeps_the_shown_state)
{
    port_curtain(TRUE);
    advance(CURTAIN_FADE);
    port_curtain_level();
    advance(1);
    CHECK_INT(port_curtain_shown(), TRUE);
    draw_off = TRUE;
    advance(3);
    CHECK_INT(port_curtain_shown(), TRUE);
}

/* ---- the chord ---- */

TEST(right_with_l_and_r_flips_16_9_and_notes_it)
{
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR);
    CHECK_INT(port_toggles[TOGGLE_WIDE], TRUE);
    CHECK_INT(port_chosen[TOGGLE_WIDE], TRUE);
    CHECK_INT(port_toggles[TOGGLE_FAST], FALSE);
    CHECK_INT(port_chosen[TOGGLE_FAST], FALSE);
    CHECK_INT(note_count, 1);
    CHECK_INT(notes[0], TOGGLE_WIDE);
    /* the next press flips it back, and stays chosen */
    frame(PDD_DGT_TL | PDD_DGT_TR);
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR);
    CHECK_INT(port_toggles[TOGGLE_WIDE], FALSE);
    CHECK_INT(port_chosen[TOGGLE_WIDE], TRUE);
    CHECK_INT(note_count, 2);
}

TEST(down_flips_60_fps)
{
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KD);
    CHECK_INT(port_toggles[TOGGLE_FAST], TRUE);
    CHECK_INT(notes[0], TOGGLE_FAST);
}

TEST(up_takes_the_readout_from_the_overlays_page)
{
    pages[0] = TRUE;
    pages[1] = FALSE;
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KU);
    CHECK_INT(page_calls, 1);
    CHECK_INT(port_toggles[TOGGLE_READOUT], TRUE);
    frame(PDD_DGT_TL | PDD_DGT_TR);
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KU);
    CHECK_INT(page_calls, 2);
    CHECK_INT(port_toggles[TOGGLE_READOUT], FALSE);
    CHECK_INT(port_chosen[TOGGLE_READOUT], TRUE);
}

TEST(left_latches_the_chord_but_flips_nothing)
{
    PDS_PERIPHERAL pad = frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KL);

    CHECK_INT(port_toggles[0] | port_toggles[1] | port_toggles[2], 0);
    CHECK_INT(note_count, 0);
    CHECK_INT(chord_latched, TRUE);
    CHECK_INT(pad.on, 0);
}

TEST(two_fresh_directions_at_once_flip_both)
{
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR | PDD_DGT_KD);
    CHECK_INT(port_toggles[TOGGLE_WIDE], TRUE);
    CHECK_INT(port_toggles[TOGGLE_FAST], TRUE);
    CHECK_INT(note_count, 2);
    CHECK_INT(notes[0], TOGGLE_WIDE);
    CHECK_INT(notes[1], TOGGLE_FAST);
}

TEST(a_held_direction_flips_once)
{
    int i;

    for (i = 0; i < 5; i++) {
        frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR);
    }
    CHECK_INT(port_toggles[TOGGLE_WIDE], TRUE);
    CHECK_INT(note_count, 1);
}

TEST(a_direction_held_before_l_and_r_does_nothing)
{
    /* the direction is no longer fresh once L and R come */
    frame(PDD_DGT_KR);
    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR);
    CHECK_INT(port_toggles[TOGGLE_WIDE], FALSE);
    CHECK_INT(chord_latched, FALSE);
}

TEST(l_or_r_alone_with_a_direction_is_no_chord)
{
    PDS_PERIPHERAL pad = frame(PDD_DGT_TL | PDD_DGT_KR);

    CHECK_INT(port_toggles[TOGGLE_WIDE], FALSE);
    CHECK_INT(pad.on, PDD_DGT_TL | PDD_DGT_KR);
    frame(0);
    pad = frame(PDD_DGT_TR | PDD_DGT_KD);
    CHECK_INT(port_toggles[TOGGLE_FAST], FALSE);
    CHECK_INT(pad.on, PDD_DGT_TR | PDD_DGT_KD);
    CHECK_INT(pad.l, 255);
}

TEST(the_latched_chord_hides_l_r_and_the_pad_from_the_game)
{
    PDS_PERIPHERAL pad = frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR |
                               PDD_DGT_TA | PDD_DGT_ST);

    /* A and start pass, the chord's buttons and both triggers don't */
    CHECK_INT(pad.on, PDD_DGT_TA | PDD_DGT_ST);
    CHECK_INT(pad.press, PDD_DGT_TA | PDD_DGT_ST);
    CHECK_INT(pad.l, 0);
    CHECK_INT(pad.r, 0);
}

TEST(the_latch_holds_until_l_r_and_the_pad_are_all_up)
{
    PDS_PERIPHERAL pad;

    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR);
    /* R up but L and the d-pad held: still hidden */
    pad = frame(PDD_DGT_TL | PDD_DGT_KR);
    CHECK_INT(pad.on, 0);
    CHECK_INT(pad.l, 0);
    /* the d-pad alone: still hidden */
    pad = frame(PDD_DGT_KL);
    CHECK_INT(pad.on, 0);
    /* only A: the latch lets go, and the game sees A */
    pad = frame(PDD_DGT_TA);
    CHECK_INT(chord_latched, FALSE);
    CHECK_INT(pad.on, PDD_DGT_TA);
    CHECK_INT(pad.l, 255);
    /* L again is the game's */
    pad = frame(PDD_DGT_TL);
    CHECK_INT(pad.on, PDD_DGT_TL);
}

TEST(the_latch_lets_go_on_the_frame_everything_is_up)
{
    PDS_PERIPHERAL pad;

    frame(PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KD);
    pad = frame(0);
    CHECK_INT(chord_latched, FALSE);
    CHECK_INT(pad.l, 255);
    CHECK_INT(pad.r, 128);
}

TEST(the_chord_reads_freshness_from_its_own_last_read)
{
    /* port_chord takes freshness from on against its own last on, not
     * from the pad's press */
    PDS_PERIPHERAL pad = {0};

    pad.on = PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_KR;
    pad.press = 0;
    port_chord(&pad);
    CHECK_INT(port_toggles[TOGGLE_WIDE], TRUE);
}
