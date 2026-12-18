// SKY STRIKE music. MML reference: synth.c. Tracks: lead, harmony, bass, drums.
#include "music.h"

// title: heroic march in D minor (Dm Bb C A | Dm Bb C Dm)
const tune_t SKY_TITLE = {"SKY STRIKE", 120, {
    "@1 v11 y3 o5 l8 q7 d4 a4 f e d e | f4. g a4 b-4 | >c4< b- a g4 e4 | a4 g f e2 |"
    "d4 a4 >d4 c< a | b-4. a g4 f4 | g a b- >c d4 e4 | f4 e c d2",
    "@0 v6 o4 q6 [{dfa}4]4 | [{dfb-}4]4 | [{ceg}4]4 | [{c#ea}4]4 | [{dfa}4]4 | [{dfb-}4]4 | [{ceg}4]4 | [{dfa}4]4",
    "@3 v13 o2 l8 [d d >d< d]2 | [b- b- >b-< b-]2 | [>c c >c< c<]2 | [a a >a< a]2 |"
    "[d d >d< d]2 | [b- b- >b-< b-]2 | [>c c >c< c<]2 | [d d >d< d]2",
    "v10 l8 x h s h k k s h | [k h s h k k s h]2 | k h s h s s16 s16 s s |"
    "x h s h k k s h | [k h s h k k s h]2 | k s s s16 s16 s s x4",
}};

// mission 1, BOMB THE RADAR: sunny F major, offbeat stabs (F Dm Bb C)
static const tune_t M1 = {"GREEN HILLS", 150, {
    "@1 v11 y2 o5 l8 q6 c f a f g a4 f | e d4 f a4 g f | d f b- >d c< b- a g | a4 g4 e c4 r |"
    "c f a >c d c< a f | g4 a f d4 f a | b-4 a g c4 e g | a g f c f2",
    "@0 v6 o4 l8 q4 [r {fa>c}]4 | [r {dfa}]4 | [r {dfb-}]4 | [r {ceg}]4 |"
    "[r {fa>c}]4 | [r {dfa}]4 | [r {dfb-}]4 | [r {fa>c}]4",
    "@3 v13 o2 l8 f4 >c4< f >c< f4 | d4 a4 d a d4 | b-4 >f4< b- >f< b-4 | >c4 g4 c g c4< |"
    "f4 >c4< f >c< f4 | d4 a4 d a d4 | b-4 >f4< b- >f< b-4 | >c4 g4< f4 f4",
    "v10 l8 [[k h s h k h s h]3 k h s h k s s s16 s16]2",
}};

// mission 2, DESTROY THE TANK: desert gallop in A minor (Am G F E)
static const tune_t M2 = {"DESERT RUN", 144, {
    "@1 v11 y3 o5 l8 q7 a4 b >c d c< b a | g4 a b >d c< b g | f4 g a g f e f | g#4. a b4 g#4 |"
    ">e4 d c d e< a4 | >d4 c< b >c d< g4 | >c4< b a b >c< a4 | g#4 b4 e2",
    "@0 v6 o4 q5 [[{a>ce}8 {a>ce}16 {a>ce}16]4 | [{gb>d}8 {gb>d}16 {gb>d}16]4 |"
    "[{fa>c}8 {fa>c}16 {fa>c}16]4 | [{eg#b}8 {eg#b}16 {eg#b}16]4]2",
    "@3 v13 o2 l8 [[a a16 a16]4 | [g g16 g16]4 | [f f16 f16]4 | [e e16 e16]4]2",
    "v10 l8 [[k h s k k h s h]3 k h s h s s16 s16 s o]2",
}};

// mission 3, BOMB THE MISSILE: night-time spy theme in E minor (Em C Am B)
static const tune_t M3 = {"NIGHT RAID", 138, {
    "@2 v10 y3 o5 l8 q6 b4 r g a b >d< b | >c4< b a g e g4 | a4 r e a b >c d< | f#4 d# f# b2 |"
    "e4 g b >e4 d c< | b4 a g a4 e4 | c4 e a >c4< b a | b4 a+ b f#2",
    "@0 v5 o4 l16 q5 [[e g b g]4 | [c e g e]4 | [c e a e]4 | [d# f# b f#]4]2",
    "@3 v13 o2 l8 [e e >e< e e e >e< e | >c c >c< c c c >c< c< | a a >a< a a a >a< a | b b >b< b a a+ b b]2",
    "v10 l16 [k h h h s h h h k h k h s h h h]7 k h s s s h s s s s s s x4",
}};

// mission 4, STOP THE TANK: hard-driving D minor rock (Dm C Bb A)
static const tune_t M4 = {"TANK CHASE", 160, {
    "@1 v11 y2 o5 l8 q7 d4 f a >d4< a4 | g4 e c e g >c< g | f4 d f b- >d c< b- | a4 c#16 e16 a16 >c#16< a2 |"
    ">d4 c d f4 e d< | >c4< g e c4 e g | f4 b- >d f4 d< b- | a16 b-16 a16 g16 f e c# e a4",
    "@0 v6 o4 l8 q6 [{dfa}4. {dfa}4. {dfa}4 | {ceg}4. {ceg}4. {ceg}4 | {dfb-}4. {dfb-}4. {dfb-}4 | {c#ea}4. {c#ea}4. {c#ea}4]2",
    "@3 v13 o2 l8 [d d >d< d d >d< d d | >c c >c< c c >c< c c< | b- b- >b-< b- b- >b-< b- b- | a a >a< a a >a< a a]2",
    "v10 l8 [[k h s h k k s h]3 k s s s s16 s16 s16 s16 x4]2",
}};

// mission 5, BOMB THE HQ: the final assault, C minor (Cm Ab Bb G)
static const tune_t M5 = {"FINAL ASSAULT", 168, {
    "@1 v11 y3 o5 l8 q7 c4 e-4 g4 >c4< | >c4< b- a- g e- f g | f4 d f b-4 a- g | g4 d g b >d< b g |"
    ">c4 d e- g4 f e-< | >c4< a- >c e-4 d c< | b-4 >d< b- f4 b- >d< | >d4 c< b >d2<",
    "@0 v5 o4 l16 q5 [[c e- g >c<]4 | [c e- a- >c<]4 | [d f b- >d<]4 | [d g b >d<]4]2",
    "@3 v13 o2 l8 [>[c >c<]4< | [a- >a-<]4 | [b- >b-<]4 | [g >g<]4]2",
    "v10 l16 [k h s h k k s h k h s h k k s h]7 k s k s k s s s s s s s x4",
}};

// after mission 5: a victory lap in C major
const tune_t SKY_WIN = {"VICTORY", 126, {
    "@1 v11 y2 o5 l8 q7 g4 g >c4. <g >c< | d4 d g4. f e | c4 e g >c4< b a | g4 f d c2",
    "@0 v6 o4 l8 q4 [r {ceg}]4 | [r {dgb}]4 | [r {cfa}]2 [r {ceg}]2 | [r {dgb}]2 [r {ceg}]2",
    "@3 v13 o3 l8 c4 g4 c4 g4 | <g4 >d4 <g4 >d4 | f4 c4 c4 g4 | <g4 >d4 c4 c4",
    "v10 l8 [k h s h k h s h]3 k s s s s16 s16 s16 s16 x4",
}};

const tune_t *const SKY_MISSION[5] = {&M1, &M2, &M3, &M4, &M5};
const tune_t *const SKY_TUNES[] = {&SKY_TITLE, &M1, &M2, &M3, &M4, &M5, &SKY_WIN, NULL};
