/* numbers a test gives rand, each a fraction of its range. the last is given
 * again and again. include it ahead of the game's file, and define rand() as
 * dice() around that */
#ifndef DICE_H
#define DICE_H
#include <stdlib.h>
#include <string.h>

static int dice_numbers[32], dice_at, dice_count;

static int dice(void)
{
    int number = dice_numbers[dice_at];

    if (dice_at + 1 < dice_count) {
        dice_at++;
    }
    return number;
}

static void dice_set(int count, const double *fractions)
{
    int i;

    memset(dice_numbers, 0, sizeof dice_numbers);
    for (i = 0; i < count; i++) {
        dice_numbers[i] = (int)(fractions[i] * 32768.0);
    }
    dice_at = 0;
    dice_count = count;
}

#define DICE(...)                                                              \
    dice_set(sizeof((double[]){__VA_ARGS__}) / sizeof(double),                 \
             (double[]){__VA_ARGS__})
#endif
