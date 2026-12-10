/* Force-included (-include) into each test that compiles the game's C on
 * Windows. The C runtime's string.h declares strupr, an old name that
 * returns the string, and Ninja's ninja.h declares its own, which returns
 * nothing. No test calls either, so after string.h has its say, Ninja's
 * takes another name */
#ifndef ENGINE_TESTS_WINDOWS_H
#define ENGINE_TESTS_WINDOWS_H
#include <string.h>
#define strupr ninja_strupr
#endif
