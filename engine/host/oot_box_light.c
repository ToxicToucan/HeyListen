/* Copyright (C) 2026 Sacrappy

   A reused box light starts neutral (fork, 2026-11-28; original fix by PirateKingIsh, Longshot #2666, 251b55c4c, GPL-3.0).

   Box lights come from a pool. A light taken from the pool keeps the previous owner's rotation, half-extents, blend vectors
   and dimming factor when its new owner has no parameter resource to replace them: in Ganon's Tower, after the two Iron
   Knuckles' room, a corner box took a ceiling dimmer's half-extents (17, 4, 17) and factor 0.1 at its own place, a dark
   rectangle with a sharp edge on the floor, and the corridor flickered. nx2/oot_patches.py patch_box_light puts a call to
   hos_box_light_acquired in the box manager's acquire (f_831eaa90, at 0x831eab10: after its virtual callback, before either
   unlock, both the pool's and the light's locks held, before the new owner loads its parameters). For the box-light class
   only it puts back the constructor's 52 parameter bytes (+580..+631) and sets the transform's dirty bit (+632 bit 0); the
   owner, the position and the cached matrices are left (the game's transform update rebuilds the matrices). An owner with
   parameters still loads them afterward. HOS_OOT_BOX_LIGHT_RESET=0: off for a run. */
#include "hos.h"
#include <stdint.h>
#include <stdlib.h>

#define OOT_BOX_LIGHT_VTABLE 0x84baa5f8ull   /* (build e0f3ccfa) */

void hos_box_light_acquired(Ctx *c, uint64_t box) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("HOS_OOT_BOX_LIGHT_RESET");
        on = !(v && v[0] == '0' && !v[1]);
    }
    if (!on || !box || recomp_load64(c, box) != OOT_BOX_LIGHT_VTABLE) return;
    for (unsigned off = 580; off < 632; off += 4) recomp_store32(c, box + off, 0);
    for (unsigned off = 592; off <= 600; off += 4) recomp_store32(c, box + off, 0x3f800000u);   /* (the constructor's 1.0s) */
    recomp_store32(c, box + 628, 0x3f800000u);                                                  /* (the dimming factor: none) */
    recomp_store8(c, box + 632, (uint8_t)(recomp_load8(c, box + 632) | 1));
    static int said;
    if (!said) said = 1, hos_log("oot: a reused box light started neutral (Longshot #2666; HOS_OOT_BOX_LIGHT_RESET=0: off)");
}
