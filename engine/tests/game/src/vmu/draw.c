/* the vmu screen's drawing, src/vmu/draw.c: the clear, the shift with what
 * falls off, the pixelate's blocks, its majority and its guards, a picture
 * and the Chao unpacked from their bitmaps, the animation's frames and its
 * wrap, the sliding puzzle with its gap and the cursor's blinking box, the
 * tally of puzzles with its fives, columns and blink, and the write to the
 * lcd, packed or turned half a turn. each draw waits for the screen's
 * update */
#include "check.h"

#include <string.h>

#include "vmu/draw.c"

static Bool due = TRUE;

Bool vmu_screen_due(struct vmu_screen *screen)
{
    return due;
}

static Uint32 written_port;
static Uint8 written[BITMAP_BYTES];
static int writes;

Sint32 pdVmsLcdWrite1(Uint32 port, void *data)
{
    written_port = port;
    memcpy(written, data, BITMAP_BYTES);
    writes++;
    return 0;
}

static struct vmu_screen vmu;

static int lit_count(void)
{
    int count = 0;
    int i;

    for (i = 0; i < PIXELS; i++) {
        count += vmu.pixels[0][i] != 0;
    }
    return count;
}

static void dot(int x, int y)
{
    vmu.pixels[y][x] = 1;
}

/* ---- clear and shift ----------------------------------------------------- */

TEST(clear_every_pixel)
{
    memset(vmu.pixels, 0x77, sizeof vmu.pixels);
    vmu.ready = 9;
    vmu_clear(vmu.pixels[0]);
    CHECK_INT(lit_count(), 0);
    CHECK_INT(vmu.ready, 9);
}

TEST(shift_moves_and_drops)
{
    static const struct {
        Sint16 x, y;
        int at_x, at_y;
    } shifts[] = {{0, 0, 5, 6},   {1, 2, 6, 8},     {-5, -6, 0, 0},
                  {42, 25, 47, 31}, {43, 0, -1, -1}, {0, 26, -1, -1},
                  {-6, 0, -1, -1}, {0, -7, -1, -1}, {-100, 100, -1, -1}};
    int i;

    for (i = 0; i < 9; i++) {
        struct vmu_point by;

        memset(vmu.pixels, 0, sizeof vmu.pixels);
        vmu.pixels[6][5] = 0x5a;
        by.x = shifts[i].x;
        by.y = shifts[i].y;
        vmu_shift(&vmu, &by);
        if (shifts[i].at_x < 0) {
            CHECK_INT(lit_count(), 0);
        } else {
            CHECK_INT(lit_count(), 1);
            CHECK_INT(vmu.pixels[shifts[i].at_y][shifts[i].at_x], 0x5a);
        }
    }
}

TEST(shift_keeps_the_whole_picture_in_order)
{
    struct vmu_point by = {1, 1};
    int x;
    int y;

    for (y = 0; y < VMU_HEIGHT; y++) {
        for (x = 0; x < VMU_WIDTH; x++) {
            vmu.pixels[y][x] = (Uint8)(x + (y * 3));
        }
    }
    vmu_shift(&vmu, &by);
    for (y = 0; y < VMU_HEIGHT; y++) {
        for (x = 0; x < VMU_WIDTH; x++) {
            CHECK_INT(vmu.pixels[y][x],
                      x == 0 || y == 0 ? 0 : (Uint8)(x - 1 + ((y - 1) * 3)));
        }
    }
}

/* ---- pixelate ------------------------------------------------------------- */

TEST(pixelate_ignores_sizes_out_of_range_and_1_by_1)
{
    static const Sint16 sizes[][2] = {{0, 2},  {2, 0},  {-1, 2}, {49, 2},
                                      {2, 33}, {1, 1}};
    int i;

    for (i = 0; i < 6; i++) {
        struct vmu_point size;

        memset(vmu.pixels, 0, sizeof vmu.pixels);
        dot(0, 0);
        size.x = sizes[i][0];
        size.y = sizes[i][1];
        vmu_pixelate(&vmu, &size);
        CHECK_INT(lit_count(), 1);
        CHECK_INT(vmu.pixels[0][0], 1);
    }
}

TEST(pixelate_lights_a_block_half_lit)
{
    struct vmu_point size = {2, 2};

    memset(vmu.pixels, 0, sizeof vmu.pixels);
    /* two of the first block's four: lit */
    dot(0, 0);
    dot(1, 1);
    /* one of the next block's four: dark */
    dot(2, 0);
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), 4);
    CHECK_INT(vmu.pixels[0][0], 0xff);
    CHECK_INT(vmu.pixels[0][1], 0xff);
    CHECK_INT(vmu.pixels[1][0], 0xff);
    CHECK_INT(vmu.pixels[1][1], 0xff);
    CHECK_INT(vmu.pixels[0][2], 0);
}

TEST(pixelate_lines_and_odd_blocks)
{
    struct vmu_point size;

    /* a 1 by 2 block lights with one of its two */
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    dot(5, 3);
    size.x = 1;
    size.y = 2;
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), 2);
    CHECK_INT(vmu.pixels[2][5], 0xff);
    CHECK_INT(vmu.pixels[3][5], 0xff);
    /* a 3 by 3 block needs 4 of 9 */
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    dot(0, 0);
    dot(1, 0);
    dot(2, 0);
    size.x = 3;
    size.y = 3;
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), 0);
    dot(0, 0);
    dot(1, 0);
    dot(2, 0);
    dot(2, 2);
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), 9);
}

TEST(pixelate_clips_the_last_blocks)
{
    struct vmu_point size = {5, 5};

    /* 48 by 32 in 5s: the last column is 3 wide and the last row 2 high,
     * a 6 pixel block needing 3 */
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    dot(45, 30);
    dot(46, 30);
    dot(47, 31);
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), 6);
    CHECK_INT(vmu.pixels[30][45], 0xff);
    CHECK_INT(vmu.pixels[31][47], 0xff);
    CHECK_INT(vmu.pixels[29][45], 0);
}

TEST(pixelate_the_whole_screen)
{
    struct vmu_point size = {VMU_WIDTH, VMU_HEIGHT};
    int i;

    memset(vmu.pixels, 0, sizeof vmu.pixels);
    for (i = 0; i < PIXELS / 2 - 1; i++) {
        vmu.pixels[0][i] = 1;
    }
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), 0);
    for (i = 0; i < PIXELS / 2; i++) {
        vmu.pixels[0][i] = 1;
    }
    vmu_pixelate(&vmu, &size);
    CHECK_INT(lit_count(), PIXELS);
}

/* ---- pictures and the Chao ---------------------------------------------------- */

static Uint8 bitmap[BITMAP_BYTES];
static struct vmu_frame anim[4];

TEST(a_picture_unpacks_msb_first)
{
    memset(bitmap, 0, sizeof bitmap);
    bitmap[0] = 0x81;
    bitmap[BITMAP_BYTES - 1] = 0x01;
    anim[0].bitmap = bitmap;
    vmu_set_anim(&vmu, anim);
    memset(vmu.pixels, 0x22, sizeof vmu.pixels);
    vmu_draw_picture(&vmu);
    CHECK_INT(lit_count(), 3);
    CHECK_INT(vmu.pixels[0][0], LIT);
    CHECK_INT(vmu.pixels[0][7], LIT);
    CHECK_INT(vmu.pixels[0][6], 0);
    CHECK_INT(vmu.pixels[31][47], LIT);
}

TEST(a_picture_waits_for_the_update)
{
    anim[0].bitmap = bitmap;
    vmu_set_anim(&vmu, anim);
    memset(vmu.pixels, 0x22, sizeof vmu.pixels);
    due = FALSE;
    vmu_draw_picture(&vmu);
    vmu_draw_chao(&vmu);
    CHECK_INT(lit_count(), PIXELS);
    CHECK_INT(vmu.pixels[5][5], 0x22);
}

TEST(the_chao_in_the_middle)
{
    int x;
    int y;

    memset(bitmap, 0, sizeof bitmap);
    /* the top left, the top right and the bottom right of 24 by 24 */
    bitmap[0] = 0x80;
    bitmap[2] = 0x01;
    bitmap[71] = 0x01;
    anim[1].bitmap = bitmap;
    vmu_set_anim(&vmu, anim);
    vmu.frame = 1;
    memset(vmu.pixels, 0x22, sizeof vmu.pixels);
    vmu_draw_chao(&vmu);
    for (y = 0; y < VMU_HEIGHT; y++) {
        for (x = 0; x < VMU_WIDTH; x++) {
            Bool inside = x >= 12 && x < 36 && y >= 4 && y < 28;
            Bool lit = (x == 12 && y == 4) || (x == 35 && y == 4) ||
                       (x == 35 && y == 27);

            CHECK_INT(vmu.pixels[y][x], inside ? (lit ? LIT : 0) : 0x22);
        }
    }
}

/* ---- the animation -------------------------------------------------------- */

TEST(set_anim_starts_at_frame_0)
{
    vmu.frame = 3;
    vmu.timer = 9;
    vmu_set_anim(&vmu, anim);
    CHECK_PTR(vmu.anim, anim);
    CHECK_INT(vmu.frame, 0);
    CHECK_INT(vmu.timer, 0);
}

TEST(each_frame_shows_its_updates_then_wraps)
{
    int i;

    anim[0].bitmap = bitmap;
    anim[0].updates = 2;
    anim[1].bitmap = bitmap;
    anim[1].updates = 1;
    anim[2].bitmap = NULL;
    vmu_set_anim(&vmu, anim);
    vmu_step_anim(&vmu);
    CHECK_INT(vmu.frame, 0);
    CHECK_INT(vmu.timer, 1);
    vmu_step_anim(&vmu);
    CHECK_INT(vmu.frame, 1);
    CHECK_INT(vmu.timer, 0);
    vmu_step_anim(&vmu);
    CHECK_INT(vmu.frame, 0);
    CHECK_INT(vmu.timer, 0);
    due = FALSE;
    for (i = 0; i < 5; i++) {
        vmu_step_anim(&vmu);
    }
    CHECK_INT(vmu.timer, 0);
}

TEST(a_frame_of_0_updates_shows_one)
{
    anim[0].bitmap = bitmap;
    anim[0].updates = 0;
    anim[1].bitmap = NULL;
    vmu_set_anim(&vmu, anim);
    vmu_step_anim(&vmu);
    CHECK_INT(vmu.frame, 0);
    CHECK_INT(vmu.timer, 0);
}

/* ---- the puzzle ------------------------------------------------------------- */

static void puzzle(int blank, int cursor, int blink)
{
    int i;

    for (i = 0; i < PUZZLE_CELLS; i++) {
        vmu.tiles[i] = (Sint8)i;
    }
    vmu.blank = (Sint8)blank;
    vmu.cursor = (Sint8)cursor;
    vmu.blink = (Sint8)blink;
}

TEST(the_puzzle_frames_the_chao_and_moves_its_tiles)
{
    int x;
    int y;

    memset(vmu.pixels, 0, sizeof vmu.pixels);
    /* a mark in tile 0's top left */
    vmu.pixels[4 + 1][12 + 1] = 0x33;
    puzzle(-1, 4, BLINK_BOX);
    /* tile 0 goes to cell 8, and cell 0 shows tile 8 */
    vmu.tiles[0] = 8;
    vmu.tiles[8] = 0;
    vmu_draw_puzzle(&vmu);
    CHECK_INT(vmu.pixels[4 + 16 + 1][12 + 16 + 1], 0x33);
    CHECK_INT(vmu.pixels[4 + 1][12 + 1], 0);
    /* the frame round the Chao, moved with its tiles: the top left corner
     * now in cell 8's place, the bottom right in cell 0's */
    CHECK_INT(vmu.pixels[4 + 16][12 + 16], LIT);
    CHECK_INT(vmu.pixels[4 + 7][12 + 7], LIT);
    CHECK_INT(vmu.pixels[4 + 7][12 + 8], LIT);
    /* nothing outside the Chao but the cursor's box */
    for (y = 0; y < VMU_HEIGHT; y++) {
        for (x = 0; x < VMU_WIDTH; x++) {
            if (x < 12 - 2 || x >= 36 + 2 || y < 4 - 2 || y >= 28 + 2) {
                CHECK_INT(vmu.pixels[y][x], 0);
            }
        }
    }
}

TEST(the_gap_is_a_checkerboard)
{
    int x;
    int y;

    memset(vmu.pixels, 0x44, sizeof vmu.pixels);
    puzzle(0, 8, 0);
    vmu_draw_puzzle(&vmu);
    for (y = 0; y < TILE; y++) {
        for (x = 0; x < TILE; x++) {
            CHECK_INT(vmu.pixels[4 + y][12 + x],
                      ((x + y) & 1) ? LIT : 0);
        }
    }
    /* the rest keeps the picture */
    CHECK_INT(vmu.pixels[4 + 10][12 + 10], 0x44);
}

static int box_pixels(int cell_x, int cell_y, int inset)
{
    int count = 0;
    int x;
    int y;

    for (y = cell_y - inset; y < cell_y + TILE + inset; y++) {
        for (x = cell_x - inset; x < cell_x + TILE + inset; x++) {
            Bool edge = y == cell_y - inset || y == cell_y + TILE + inset - 1 ||
                        x == cell_x - inset || x == cell_x + TILE + inset - 1;

            if (edge) {
                count += vmu.pixels[y][x] == LIT;
            }
        }
    }
    return count;
}

TEST(the_cursors_box_blinks_in_and_out)
{
    static const int cursors[] = {0, 2, 4, 6, 8};
    int i;

    for (i = 0; i < 5; i++) {
        int cell_x = 12 + ((cursors[i] % 3) * TILE);
        int cell_y = 4 + ((cursors[i] / 3) * TILE);

        memset(vmu.pixels, 0, sizeof vmu.pixels);
        puzzle(-1, cursors[i], BLINK_BOX);
        vmu_draw_puzzle(&vmu);
        /* a pixel round the cell: 10 by 10 */
        CHECK_INT(box_pixels(cell_x, cell_y, 1), 36);
        memset(vmu.pixels, 0, sizeof vmu.pixels);
        puzzle(-1, cursors[i], 0);
        vmu_draw_puzzle(&vmu);
        /* two pixels round: 12 by 12 */
        CHECK_INT(box_pixels(cell_x, cell_y, 2), 44);
    }
}

TEST(the_box_ignores_other_blink_bits)
{
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    puzzle(-1, 4, (Sint8)(0xff & ~BLINK_BOX));
    vmu_draw_puzzle(&vmu);
    CHECK_INT(box_pixels(20, 12, 2), 44);
}

/* ---- the tally -------------------------------------------------------------- */

static Bool marked(int i)
{
    int x = 3 * ((i - 1) / 10);
    int y = 30 - (3 * ((i - 1) % 10));

    return vmu.pixels[y][x] == LIT && vmu.pixels[y + 1][x] == LIT;
}

static Bool fived(int i)
{
    int x = 3 * ((i - 1) / 10) + 1;
    int y = 30 - (3 * ((i - 1) % 10));

    return vmu.pixels[y][x] == LIT && vmu.pixels[y + 1][x] == LIT;
}

TEST(a_mark_a_puzzle_in_columns_of_ten)
{
    static const int counts[] = {0, 1, 5, 9, 10, 11, 25, 30, 31, 50};
    int k;

    for (k = 0; k < 10; k++) {
        int i;

        memset(vmu.pixels, 0, sizeof vmu.pixels);
        vmu.puzzles = (Sint8)counts[k];
        vmu.blink = 0;
        vmu_draw_tally(&vmu);
        for (i = 1; i <= 30; i++) {
            Bool shown = i <= counts[k];

            CHECK_INT(marked(i), shown);
            CHECK_INT(fived(i), shown && i % 5 == 0);
        }
        CHECK_INT(lit_count(), (counts[k] > 30 ? 30 : counts[k]) * 2 +
                                   (counts[k] > 30 ? 6 : counts[k] / 5) * 2);
    }
}

TEST(the_last_mark_blinks)
{
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    vmu.puzzles = 10;
    vmu.blink = BLINK_TALLY;
    vmu_draw_tally(&vmu);
    CHECK_INT(marked(9), TRUE);
    CHECK_INT(marked(10), FALSE);
    CHECK_INT(fived(10), FALSE);
    CHECK_INT(fived(5), TRUE);
    /* past 30 the last mark shown does not blink */
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    vmu.puzzles = 31;
    vmu_draw_tally(&vmu);
    CHECK_INT(marked(30), TRUE);
    /* other bits do not hide it */
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    vmu.puzzles = 3;
    vmu.blink = (Sint8)(0xff & ~BLINK_TALLY);
    vmu_draw_tally(&vmu);
    CHECK_INT(marked(3), TRUE);
}

TEST(a_negative_tally_marks_nothing)
{
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    vmu.puzzles = -5;
    vmu_draw_tally(&vmu);
    CHECK_INT(lit_count(), 0);
}

/* ---- the write ---------------------------------------------------------------- */

TEST(the_write_packs_msb_first)
{
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    vmu.pixels[0][0] = 1;
    vmu.pixels[0][9] = 0x80;
    vmu.pixels[31][47] = 0xff;
    vmu.ready = 1;
    vmu.direction = PDD_LCD_DIRECTION_NORMAL;
    vmu.lcd = 0x42;
    vmu_write(&vmu);
    CHECK_INT(writes, 1);
    CHECK_INT(written_port, 0x42);
    CHECK_INT(written[0], 0x80);
    CHECK_INT(written[1], 0x40);
    CHECK_INT(written[BITMAP_BYTES - 1], 0x01);
    CHECK_INT(written[2], 0);
}

TEST(a_flipped_lcd_takes_the_bitmap_turned)
{
    static const int directions[] = {PDD_LCD_DIRECTION_FLIP};
    int i;

    for (i = 0; i < 1; i++) {
        memset(vmu.pixels, 0, sizeof vmu.pixels);
        vmu.pixels[0][0] = 1;
        vmu.pixels[0][9] = 1;
        vmu.pixels[31][47] = 1;
        vmu.ready = 1;
        vmu.direction = (Sint8)directions[i];
        vmu_write(&vmu);
        CHECK_INT(written[BITMAP_BYTES - 1], 0x01);
        CHECK_INT(written[BITMAP_BYTES - 2], 0x02);
        CHECK_INT(written[0], 0x80);
        CHECK_INT(written[1], 0);
    }
}

TEST(other_directions_write_unturned)
{
    static const int directions[] = {PDD_LCD_DIRECTION_LEFT,
                                     PDD_LCD_DIRECTION_RIGHT, -1};
    int i;

    for (i = 0; i < 3; i++) {
        memset(vmu.pixels, 0, sizeof vmu.pixels);
        vmu.pixels[0][0] = 1;
        vmu.ready = 1;
        vmu.direction = (Sint8)directions[i];
        vmu_write(&vmu);
        CHECK_INT(written[0], 0x80);
        CHECK_INT(written[BITMAP_BYTES - 1], 0);
    }
}

TEST(the_write_needs_a_ready_lcd_and_the_update)
{
    static const int readies[] = {0, 2, -1};
    int i;

    for (i = 0; i < 3; i++) {
        vmu.ready = (Sint8)readies[i];
        vmu_write(&vmu);
    }
    vmu.ready = 1;
    due = FALSE;
    vmu_write(&vmu);
    CHECK_INT(writes, 0);
}

TEST(a_full_and_an_empty_screen)
{
    int i;

    memset(vmu.pixels, 0xff, sizeof vmu.pixels);
    vmu.ready = 1;
    vmu_write(&vmu);
    for (i = 0; i < BITMAP_BYTES; i++) {
        CHECK_INT(written[i], 0xff);
    }
    vmu.direction = PDD_LCD_DIRECTION_FLIP;
    memset(vmu.pixels, 0, sizeof vmu.pixels);
    memset(written, 0x11, sizeof written);
    vmu_write(&vmu);
    for (i = 0; i < BITMAP_BYTES; i++) {
        CHECK_INT(written[i], 0);
    }
}
