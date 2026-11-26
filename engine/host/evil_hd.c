/* (fork, 2026-11-25) Adapted from Triforce ecb4d5cc9 (v0.8.3), host/evil_hd.c, GPL-3.0-or-later,
   git.triforceproject.com/triforce/source; credit to the Triforce developers.

   Evil HD part 1, the foliage's render distance (host/evil_hd.h has why and the rule). In this fork there is no Graphics row:
   OFF unless HOS_EVIL_HD=1; HOS_EVIL_HD_DIST=<1..4> the factor (4). Off, nothing of the game is written. Called on each present
   (host/nn_vi.c hos_vi_native_presented); the switches are read once, so it writes at the first present at most, before the
   game's first area (the foliage system keeps an area's distances from its first visit in a run). */
#include "hos.h"
#include "evil_hd.h"
#include <stdlib.h>
#include <string.h>

void hos_evil_hd_tick(void) {
    static int done;
    if (done) return;
    done = 1;
    const float f = evil_hd_factor(0, getenv("HOS_EVIL_HD"), getenv("HOS_EVIL_HD_DIST"));
    if (f == 1.0f) return;
    float have[EVIL_HD_FOLIAGE_COUNT], want[EVIL_HD_FOLIAGE_COUNT];
    memcpy(have, GP(EVIL_HD_FOLIAGE_DEFAULTS), sizeof have);
    if (!evil_hd_foliage_known(have)) {   /* (another game version: these bytes are something else) */
        hos_log("evil hd: main+0x3eefd38 holds %g, %g, %g ..., not the foliage's distances this build knows: left alone",
                (double)have[0], (double)have[1], (double)have[2]);
        return;
    }
    evil_hd_foliage(f, want);
    memcpy(GP(EVIL_HD_FOLIAGE_DEFAULTS), want, sizeof want);
    hos_log("evil hd: on (HOS_EVIL_HD=1): the foliage drawn %.2fx as far (grass %.0f and %.0f m, ornaments %.0f m, shoot leaves %.0f m, "
            "low trees %.0f m and their shadows %.0f m; Triforce's Evil HD part 1)",
            (double)f, (double)want[0], (double)want[1], (double)want[2], (double)want[3], (double)want[5], (double)want[4]);
}
