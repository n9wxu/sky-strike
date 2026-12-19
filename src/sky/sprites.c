// Letters: gfx.c pal().
#include "sprites.h"
#include "sprites_hd.h"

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

const sprite_t SPR_SHIP = SPR2(S_SHIP, S_SHIP_HD), SPR_MOTHER = SPR2(S_MOTHER, S_MOTHER_HD), SPR_CRATE = SPR2(S_CRATE, S_CRATE_HD),
    SPR_JET = SPR2(S_JET, S_JET_HD), SPR_BOMBER = SPR2(S_BOMBER, S_BOMBER_HD), SPR_BALLOON = SPR2(S_BALLOON, S_BALLOON_HD),
    SPR_TANK = SPR2(S_TANK, S_TANK_HD), SPR_MTANK = SPR2(S_MTANK, S_MTANK_HD),
    SPR_MINITANK = SPR2(S_MINITANK, S_MINITANK_HD), SPR_TREE = SPR2(S_TREE, S_TREE_HD), SPR_HOUSE = SPR2(S_HOUSE, S_HOUSE_HD),
    SPR_CACTUS = SPR2(S_CACTUS, S_CACTUS_HD), SPR_RADAR1 = SPR2(S_RADAR1, S_RADAR1_HD), SPR_RADAR2 = SPR2(S_RADAR2, S_RADAR2_HD),
    SPR_HQ = SPR2(S_HQ, S_HQ_HD);
