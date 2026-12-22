/* modules/al_race/tune.c: the race's tuner on the second pad */
#include "check.h"

#include "al_race/tune.c"

static PDS_PERIPHERAL pad;
static Float values[25];
static struct tune_entry entries[25];
static const char *label;

void njPrintC(Int loc, const char *text)
{
    label = text;
}

static void begin(int count)
{
    int i;

    per_info[TUNE_PAD] = &pad;
    tune_reset();
    for (i = 0; i < count; i++) {
        entries[i].value = &values[i];
        entries[i].step = 0.5F;
        entries[i].label = i & 1 ? "odd" : "even";
        tune_add(&entries[i]);
    }
}

static void press(Uint32 button)
{
    pad.press = button;
    tune_step();
    pad.press = 0;
}

TEST(with_no_entries_it_does_nothing)
{
    begin(0);
    tune_add(NULL);
    press(PDD_DGT_KL);
    CHECK_INT(tune_current, 0);
    CHECK_PTR(label, NULL);
}

TEST(the_entries_go_round)
{
    begin(3);
    press(PDD_DGT_KL);
    CHECK_INT(tune_current, 2);
    press(PDD_DGT_KR);
    CHECK_INT(tune_current, 0);
    press(PDD_DGT_KR);
    CHECK_STR(label, "odd");
}

TEST(up_and_down_step_only_the_shown_one)
{
    begin(3);
    press(PDD_DGT_KR);
    pad_held_live[TUNE_PAD] = PDD_DGT_KU;
    tune_step();
    tune_step();
    CHECK_FLOAT(values[1], 1.0F);
    pad_held_live[TUNE_PAD] = PDD_DGT_KD;
    tune_step();
    CHECK_FLOAT(values[1], 0.5F);
    CHECK_FLOAT(values[0], 0.0F);
    CHECK_FLOAT(values[2], 0.0F);
}

TEST(past_twenty_entries_are_dropped)
{
    begin(25);
    CHECK_INT(tune_last, 19);
    CHECK_PTR(tune_entries[19], &entries[19]);
}
