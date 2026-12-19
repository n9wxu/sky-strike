// Letters: gfx.c pal().
#include "sprites.h"

static const char *const S_SHIP[] = {
    "...SS.............",
    "...WWS............",
    "..sWWWWWWWWWC.....",
    "OYWWWWWWWWWWWWWCC.",
    "..sWWWWWWWWWWS....",
    "....SSWW..........",
    "......S...........",
};
static const char *const S_MOTHER[] = {
    "........PPPPPPPP........",
    "....PPPPMMMMMMMMPPPP....",
    "..PPMMCCMMCCMMCCMMCCPP..",
    "PPPPPPPPPPPPPPPPPPPPPPPP",
    "..bbbb............bbbb..",
};
static const char *const S_CRATE[] = {
    "...WWWWW...",
    ".WWWRWRWWW.",
    "WWWWWWWWWWW",
    "S.........S",
    ".S.......S.",
    "..S.....S..",
    "...S...S...",
    "....S.S....",
    "...NNNNN...",
    "...NYNYN...",
    "...NNNNN...",
};
static const char *const S_JET[] = {
    "...........RR.",
    "......SSSSSRR.",
    "CSSSSSSSSSSSSR",
    ".DSSSSSSSSSS..",
    ".........DD...",
};
static const char *const S_BOMBER[] = {
    "..................bb..",
    "....CCCCCCCCCCCCCbbb..",
    "CcBBBBBBBBBBBBBBBBBBBB",
    ".BBBBBBBBBBBBBBBBBBBB.",
    ".....DD.......DD......",
};
static const char *const S_BALLOON[] = {
    "...RRR...",
    ".RRYYYRR.",
    "RRYYRYYRR",
    "RYYRRRYYR",
    "RRYYRYYRR",
    ".RRYYYRR.",
    "..RRYRR..",
    "...RYR...",
    "...S.S...",
    "...S.S...",
    "...NNN...",
    "...NNN...",
};
static const char *const S_TANK[] = {
    "..........gggggg..........",
    ".........gGGGGGGgSSSSSSSSS",
    "........gggggggggg........",
    "....gggggggggggggggggg....",
    "..gGGGGGGGGGGGGGGGGGGGGg..",
    ".gggggggggggggggggggggggg.",
    "DDDDDDDDDDDDDDDDDDDDDDDDDD",
    "DsDDsDDsDDsDDsDDsDDsDDsDDD",
    "DDsDDsDDsDDsDDsDDsDDsDDsDD",
    ".DDDDDDDDDDDDDDDDDDDDDDDD.",
};
static const char *const S_MTANK[] = {
    "...................RR.....",
    ".................SSRW.....",
    "...............SSSS.......",
    ".............SSSS.........",
    "..........ggSSgg..........",
    "........gggggggggg........",
    "....gggggggggggggggggg....",
    "..gGGGGGGGGGGGGGGGGGGGGg..",
    ".gggggggggggggggggggggggg.",
    "DDDDDDDDDDDDDDDDDDDDDDDDDD",
    "DsDDsDDsDDsDDsDDsDDsDDsDDD",
    "DDsDDsDDsDDsDDsDDsDDsDDsDD",
    ".DDDDDDDDDDDDDDDDDDDDDDDD.",
};
static const char *const S_MINITANK[] = {
    "....NNNN......",
    "SSSSNNNNNN....",
    "..NNNNNNNNNN..",
    ".NNNNNNNNNNNN.",
    "DDDDDDDDDDDDDD",
    "DsDDsDDsDDsDDD",
    ".DDDDDDDDDDDD.",
};
static const char *const S_TREE[] = {
    "....ggg....",
    "..ggGGGgg..",
    ".gGGGgGGGg.",
    "gGGgGGGGGGg",
    "gGGGGGGgGGg",
    ".gGGGGGGGg.",
    "gGGgGGGGGGg",
    ".gGGGGGgGg.",
    "..ggGGGgg..",
    "....gNg....",
    ".....N.....",
    ".....N.....",
    "....NNN....",
};
static const char *const S_HOUSE[] = {
    "......R......",
    "....RRRRR....",
    "..RRRRRRRRR..",
    "RRRRRRRRRRRRR",
    ".TTTTTTTTTTT.",
    ".TCCTTTTTCCT.",
    ".TCCTTNNTCCT.",
    ".TTTTTNNTTTT.",
};
static const char *const S_CACTUS[] = {
    "...g...",
    "..gGg..",
    "..gGg.g",
    "g.gGg.G",
    "G.gGgGG",
    "GGgGg..",
    "..gGg..",
    "..gGg..",
    "..gGg..",
};
static const char *const S_RADAR1[] = {
    "SS...........",
    ".sSS.........",
    "..sSSS....R..",
    "...sSSSS.R...",
    "....sSSSSS...",
    ".....sSSSSS..",
    "......sSSSSS.",
    "........SS...",
    ".......SSSS..",
    "......SSSSSS.",
    "....DDDDDDDD.",
};
static const char *const S_RADAR2[] = {
    "...........SS",
    ".........SSs.",
    "..R....SSSs..",
    "...R.SSSSs...",
    "...SSSSSs....",
    "..SSSSSs.....",
    ".SSSSSs......",
    "...SS........",
    "..SSSS.......",
    ".SSSSSS......",
    ".DDDDDDDD....",
};
static const char *const S_HQ[] = {
    "..............RR..............",
    "..............RRRR............",
    "..............S...............",
    "........SSSSSSSSSSSSSS........",
    "......SSSssssssssssssSSS......",
    "....SSSssYssYssYssYssssSSS....",
    "..SSSSSSSSSSSSSSSSSSSSSSSSSS..",
    "..SsYsYsYsYsYsYsYsYsYsYsYsSS..",
    "..SssssssssssssssssssssssssS..",
    "..SsYsYsYsYsDDDDDsYsYsYsYsSS..",
    "..SssssssssssDDDDDssssssssSS..",
    "DDDDDDDDDDDDDDDDDDDDDDDDDDDDDD",
};

const sprite_t SPR_SHIP = SPR(S_SHIP), SPR_MOTHER = SPR(S_MOTHER), SPR_CRATE = SPR(S_CRATE),
    SPR_JET = SPR(S_JET), SPR_BOMBER = SPR(S_BOMBER), SPR_BALLOON = SPR(S_BALLOON),
    SPR_TANK = SPR(S_TANK), SPR_MTANK = SPR(S_MTANK),
    SPR_MINITANK = SPR(S_MINITANK), SPR_TREE = SPR(S_TREE), SPR_HOUSE = SPR(S_HOUSE),
    SPR_CACTUS = SPR(S_CACTUS), SPR_RADAR1 = SPR(S_RADAR1), SPR_RADAR2 = SPR(S_RADAR2),
    SPR_HQ = SPR(S_HQ);
