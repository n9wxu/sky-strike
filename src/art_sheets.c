// The sprite sheets, built into the program (make art makes them).
#include "art.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wc23-extensions"
#endif

const unsigned char ART_SHEET_U16[] = {
#embed "../res/art/sky_strike_u16.png"
};
const unsigned char ART_SHEET_U8[] = {
#embed "../res/art/sky_strike_u8.png"
};
const size_t ART_SHEET_U16_SIZE = sizeof ART_SHEET_U16;
const size_t ART_SHEET_U8_SIZE = sizeof ART_SHEET_U8;
