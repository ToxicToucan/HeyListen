/* (fork, 2026-11-25) Adapted from Triforce ecb4d5cc9 (v0.8.3), host/evil_hd.c, GPL-3.0-or-later,
   git.triforceproject.com/triforce/source; credit to the Triforce developers.

   Evil HD part 1, the foliage's render distance (host/evil_hd.h has why and the rule). The Graphics tab's Evil HD row
   (HL_OPT_EVIL_HD, which the renderer answers with HOS_EVIL_HD=0 or 1 over the row: gpu/vk/vk_menu.cpp evil_hd_now; Off by default),
   HOS_EVIL_HD_DIST=<1..4> the factor (4). Off, nothing of the game is written. Called on each present (host/nn_vi.c
   hos_vi_native_presented); the foliage system keeps an area's distances from its first visit in a run, so a change mid-run
   reaches only the areas not visited yet (the row's note says: from the next start). */
#include "hos.h"
#include "evil_hd.h"
#include "../gpu/vk/vk_opt_ids.h"
#include <stdlib.h>
#include <string.h>

int rx_option(int id, int otherwise);

void hos_evil_hd_tick(void) {
    static int looked, refused;
    static const char *dist;
    static float applied = 1.0f;   /* (what the defaults hold now: the image as loaded has the game's own) */
    if (!looked) {
        looked = 1;
        dist = getenv("HOS_EVIL_HD_DIST");
    }
    /* (the row as the renderer answers it, HOS_EVIL_HD over it there: so "mode" is left to the row's answer here) */
    const float f = evil_hd_factor(rx_option(HL_OPT_EVIL_HD, 0), NULL, dist);
    if (f == applied || refused) return;
    float have[EVIL_HD_FOLIAGE_COUNT], want[EVIL_HD_FOLIAGE_COUNT];
    memcpy(have, GP(EVIL_HD_FOLIAGE_DEFAULTS), sizeof have);
    if (!evil_hd_foliage_known(have)) {   /* (another game version: these bytes are something else) */
        refused = 1;
        hos_log("evil hd: main+0x3eefd38 holds %g, %g, %g ..., not the foliage's distances this build knows: left alone",
                (double)have[0], (double)have[1], (double)have[2]);
        return;
    }
    evil_hd_foliage(f, want);
    memcpy(GP(EVIL_HD_FOLIAGE_DEFAULTS), want, sizeof want);
    applied = f;
    hos_log("evil hd: %s: the foliage drawn %.2fx as far (grass %.0f and %.0f m, ornaments %.0f m, shoot leaves %.0f m, low trees %.0f m "
            "and their shadows %.0f m) in the areas not visited yet this run (Triforce's Evil HD part 1; HOS_EVIL_HD, HOS_EVIL_HD_DIST)",
            f == 1.0f ? "off" : "on", (double)f, (double)want[0], (double)want[1], (double)want[2], (double)want[3], (double)want[5],
            (double)want[4]);
}
