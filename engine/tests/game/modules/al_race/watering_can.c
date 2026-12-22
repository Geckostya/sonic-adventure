/* modules/al_race/watering_can.c: a watering can for a racing Chao */
#include "check.h"

#include "al_race/watering_can.c"

#define TOY_INIT watering_can_init
#define TOY_TELL watering_can_tell
#define TOY_STEP watering_can_step
#define TOY_DESTROY watering_can_destroy
#define TOY_USE WATERING_CAN_WATER
#define TOY_DONE WATERING_CAN_DONE
#define TOY_KIND WATERING_CAN_KIND
#include "toy.h"
