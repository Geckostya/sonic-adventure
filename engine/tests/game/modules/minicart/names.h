/* what the cases of modules/stg03/cart.c call the names of
 * modules/minicart/e_cart.c. include it after the game's file */
#ifndef TESTS_GAME_MINICART_NAMES_H
#define TESTS_GAME_MINICART_NAMES_H

#define CART(task) (EXTRA(task)->cart)
#define cart_step enemy_cart_step
#define cart_autopilot cart_race_over
#define cart_wheel_1_object cart_wheel_a_object
#define cart_wheel_2_object cart_wheel_b_object
#define cart_big_wheel_1_object cart_big_wheel_a_object
#define cart_big_wheel_2_object cart_big_wheel_b_object
#define cart_e102_wheel_1_object cart_e102_wheel_a_object
#define cart_e102_wheel_2_object cart_e102_wheel_b_object

#endif
