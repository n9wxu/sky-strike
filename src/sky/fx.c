#include "sky.h"
#include "art.h"

int blast_ticks(bool big) {
    return ART_ASSETS[big ? ART_EXPLOSION_LARGE : ART_EXPLOSION_SMALL].frames * BLAST_TICKS_PER_FRAME;
}

static void add_blast(float x, float y, bool big) {
    for (int i = 0; i < MAX_BLAST; i++)
        if (!G.blasts[i].ticks) { G.blasts[i] = (blast_t){x, y, (uint8_t)blast_ticks(big), big}; return; }
}

// sx: screen x; the particles live in the world
void explode(float sx, float y, uint16_t c1, uint16_t c2, int n, float force) {
    if (n >= 8) add_blast(sx + G.camx, y, n >= 40);
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < MAX_PART; i++) {
            if (G.parts[i].life == 0) {
                part_t *p = &G.parts[i];
                p->x = sx + G.camx; p->y = y;
                p->vx = rndf(-force, force); p->vy = rndf(-force * 1.2f, force * 0.6f);
                p->life = (uint8_t)rndi(10, 26);
                p->col = (rnd() & 1) ? c1 : c2;
                break;
            }
        }
    }
}

void update_fx(void) {
    for (int i = 0; i < MAX_BLAST; i++)
        if (G.blasts[i].ticks) G.blasts[i].ticks--;
    for (int i = 0; i < MAX_PART; i++) {
        part_t *p = &G.parts[i];
        if (!p->life) continue;
        p->life--;
        p->x += p->vx; p->y += p->vy; p->vy += 0.08f;
        if (p->y >= GROUND_Y) { p->y = GROUND_Y - 1; p->vy *= -0.3f; p->vx *= 0.6f; }
    }
}

void init_stars(void) {
    for (int i = 0; i < NSTARS; i++) {
        G.stars[i].x = (int16_t)rndi(0, SCR_W - 1);
        G.stars[i].y = (int16_t)rndi(HUD_H, GROUND_Y - 4);
        G.stars[i].layer = (uint8_t)rndi(1, 3);
    }
}
