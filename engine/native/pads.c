/* the first pad's record, which play's live pad, a script of keys or the
 * run's script fills. the link's --wrap sends the game's calls of pad_scan to
 * __wrap_pad_scan. its hooks (native.h) may stand in for the keys, and run
 * either side of the game's scan.
 *
 * the console's peripheral server fills the record at each vertical blank,
 * whatever the game does, and the game's scan only reads it. a frame of two
 * steps counts on that: it scans at each step, and keeps for the frame the
 * presses the record holds after each wait between its steps
 * (src/stage/stage.c's stage_run_action). so the record takes a sample at
 * each vsync, as native_vsync counts them, and a scan samples only where no
 * vsync has come since the last. a press or release a sample finds stays in
 * the record until a scan has read it, so a scan after two vsyncs holds
 * both's */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "native.h"

void __real_pad_scan(void);

int native_scripted;
static FILE *keys;
static struct native_pad *pad_record;

void native_pad_record(void *pad)
{
    pad_record = pad;
}

/* open the script of keys at path. each line holds a vsync in decimal and the
 * buttons held from it, Shinobi's PDD_DGT bits in hex. a line may go on
 * with the stick's x and y, from -128 to 127. both are 0 where it doesn't. a
 * line of any other form ends the script, and its last pad stays held */
void native_keys_open(const char *path)
{
    if (!(keys = fopen(path, "r"))) {
        fprintf(stderr, "sa1: no keys at %s\n", path);
        exit(2);
    }
    native_scripted = 1;
}

static void next_keys(void)
{
    static unsigned long at;
    static uint32_t held, next;
    static int x, y, next_x, next_y;
    uint32_t last = pad_record->on;
    char line[128];

    while (keys && native_vsyncs >= at) {
        held = next;
        x = next_x;
        y = next_y;
        next_x = next_y = 0;
        if (!fgets(line, sizeof line, keys) ||
            sscanf(line, "%lu %x %d %d", &at, &next, &next_x, &next_y) < 2) {
            fclose(keys);
            keys = NULL;
        }
    }
    pad_record->x1 = (int16_t)x;
    pad_record->y1 = (int16_t)y;
    pad_record->on = held;
    pad_record->off = ~held;
    pad_record->press = held & ~last;
    pad_record->release = last & ~held;
}

void (*native_pad_read)(void *pad);

/* the presses and releases no scan has read yet, and whether a sample has
 * come since the last scan */
static uint32_t unread_press, unread_release;
static int sampled;

/* one sample of the pad: the live pad's, else the keys', then the run's
 * script's where it holds the pad. its presses and releases join the
 * unread */
static void sample(void)
{
    uint32_t before = pad_record->on;

    if (native_pad_read) {
        native_pad_read(pad_record);
    } else if (!native_hook_pads()) {
        next_keys();
    }
    native_debug_scan(pad_record);
    unread_press |= pad_record->on & ~before;
    unread_release |= before & ~pad_record->on;
    pad_record->press = unread_press;
    pad_record->release = unread_release;
    sampled = 1;
}

void native_pads_vsync(void)
{
    if (pad_record) {
        sample();
    }
}

void __wrap_pad_scan(void)
{
    if (pad_record) {
        if (!sampled) {
            sample();
        }
        sampled = 0;
        if (native_pad_read || !native_hook_pads()) {
            sa1_chord(pad_record);
        }
    }
    native_hook_pad_scan(pad_record);
    __real_pad_scan();
    unread_press = unread_release = 0;
    native_hook_pad_scanned();
}
