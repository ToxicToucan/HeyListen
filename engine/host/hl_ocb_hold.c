/* (HeyListen, ported from Longshot c88f70440 by SadTransGirl, #1814) The neighbouring map the OptimizeChangeBank thread preloads,
   kept while the game's choice only flickers: the lifted f_832b9880 hands its choice to hos_oot_ocb_pick before it asks for
   the unit and lets the others go. Upstream edits the lifted text in nx2/oot_patches.py (patch_ocb_hold); here it is a lift
   hook, HL_OCB_HOOK below (nx2/hl_gates.py puts the call after the label of the choice, when the function's text hashes as
   recorded); host/oot_ocb_hold.h has why and the rule.
   HOS_OCB_HOLD_MS=<ms>: a new choice is taken once it has stayed the choice that long (OCB_HOLD_DEFAULT_MS with no switch);
   0 or off: the game's own choice at every frame. */
#include "hl_host.h"
#include "oot_ocb_hold.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>

#define OCB_HOLD_DEFAULT_MS 2000

HL_OCB_HOOK(832b9880, "2d720feb43b1f764");   /* the preload manager's update: its choice of the neighbouring map to preload */

static OotOcbHold hold = OOT_OCB_HOLD_INIT;
static SRWLOCK hold_lock = SRWLOCK_INIT;   /* (one manager, updated once a frame; this does not rely on it) */
static int64_t hold_ns = -1;               /* (read once, under hold_lock) */
static int no_preload;                     /* (under hold_lock: HOS_OCB_PRELOAD, no neighbour preloaded) */
static long long calls, held_back, taken;  /* (under hold_lock: the log's counts) */

static uint64_t guest_load(void *ctx, uint64_t addr, int size) {
    Ctx *c = (Ctx *)ctx;
    return size == 1 ? recomp_load8(c, addr) : size == 4 ? recomp_load32(c, addr) : recomp_load64(c, addr);
}

/* chosen: the update's unit (x21, its low 32 bits; 0xffffffff none); mgr: the manager (x19). The unit it goes on with */
uint64_t hos_oot_ocb_pick(Ctx *c, uint64_t mgr, uint64_t chosen) {
    const int want = (int)(uint32_t)chosen;
    AcquireSRWLockExclusive(&hold_lock);
    if (hold_ns < 0) {
        /* HOS_OCB_HOLD_MS (default 2000): how many ms a new neighbouring map must stay the game's choice before its preload
           replaces the one held; 0 or off: the game's own choice at every frame (Castle Town's market flickered between two). */
        hold_ns = oot_ocb_hold_ms(getenv("HOS_OCB_HOLD_MS"), OCB_HOLD_DEFAULT_MS) * 1000000;
        if (hold_ns > 0)
            hos_log("ocb: a new neighbour to preload is taken once it stays the choice %lld ms (HOS_OCB_HOLD_MS; 0: the "
                    "game's own at every frame)", (long long)(hold_ns / 1000000));
        /* (Longshot 0bf5fbef0, #2900) HOS_OCB_PRELOAD unset or 0: no neighbouring map preloaded during play, an area loads
           when it is entered; 1: the game's preload with the hold, as before */
        no_preload = !oot_ocb_preload_on(getenv("HOS_OCB_PRELOAD"));
        if (no_preload)
            hos_log("ocb: no neighbouring map preloaded during play: an area loads when it is entered (HOS_OCB_PRELOAD=1: "
                    "the game's preload)");
    }
    int out = want;
    if (no_preload) out = oot_ocb_none(guest_load, c, mgr, want);
    else if (hold_ns > 0) {
        const int held = oot_ocb_held(guest_load, c, mgr), before = hold.cand;
        out = oot_ocb_pick(&hold, want, held, hold_ns, hos_now_ns());
        calls++;
        if (held >= 0 && want != held) {
            if (out == want) taken++;                     /* (stayed the choice long enough: the game's change) */
            else if (hold.cand != before) held_back++;    /* (a new other choice, held back) */
        }
        if (calls % 18000 == 0)
            hos_log("ocb: %lld choices of another neighbour held back, %lld taken, in %lld updates", held_back, taken, calls);
    }
    ReleaseSRWLockExclusive(&hold_lock);
    return (uint64_t)(uint32_t)out;
}
