/* Sofdec's setup before syHwInit, which moves exceptions and interrupts to a
 * stack of their own */
#include <sg_xpt.h>
#include <shinobi.h>
#include <sofdec.h>

/* Shinobi's interrupt mode and stack, which syHwInit passes to syIntInit.
 * syhw.c defines sygIntMode const, which puts it in the constant section. this
 * declaration drops the const, and mwPlyPreInitSofdec writes it there: the
 * section is in RAM, so the store takes effect */
extern Uint32 sygIntMode;
extern void *sygIntStack;

Uint32 mwsfdg_intStack[MWSFD_INT_STACK_WORDS];

#ifdef SA_US
/* a Shinobi call new in the US library (US 0x8c5fbb60): given a stack and
 * its size in words, it sets the interrupt stack mode and the stack's top
 * itself, and returns -1 for a NULL stack */
Sint32 us_sy_set_int_stack_8c5fbb60(Uint32 *stack, Sint32 words);

/* the US library hands the stack to Shinobi instead of writing its
 * variables */
void mwPlyPreInitSofdec(void)
{
    us_sy_set_int_stack_8c5fbb60(mwsfdg_intStack, MWSFD_INT_STACK_WORDS);
}
#else
void mwPlyPreInitSofdec(void)
{
    sygIntMode = SYD_INT_MODE_INTSTACK;
    sygIntStack = mwsfdg_intStack + MWSFD_INT_STACK_WORDS;
}
#endif
