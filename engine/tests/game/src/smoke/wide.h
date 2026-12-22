/* Sint32 64 bits wide in the game's own headers and sources, the SDK's read
 * first with theirs: a table that casts an object's address to it, as a
 * task_spec's var does, holds the host's 64-bit address. a 32-bit
 * host's fits as it is */
#ifndef WIDE_H
#define WIDE_H

#include <kamui.h>
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdlib.h>

#if defined(_WIN64) || defined(__LP64__)
#define Sint32 long long
#endif

#endif
