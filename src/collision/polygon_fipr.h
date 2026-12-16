/* polygon.c's US polygon_distance2_fipr, for the asmcode route only */
/* clang-format off */
#pragma inline_asm(polygon_distance2_fipr)
Float polygon_distance2_fipr(Float *from, Float *to)
{
        FMOV.S      @R4+,FR4
        FMOV.S      @R5+,FR3
        FMOV.S      @R4+,FR5
        FMOV.S      @R5+,FR0
        FMOV.S      @R4,FR6
        FSUB        FR3,FR4
        FMOV.S      @R5,FR3
        FSUB        FR0,FR5
        FSUB        FR3,FR6
        FLDI0       FR7
        FIPR        FV4,FV4
        FMOV        FR7,FR0
}
/* clang-format on */
