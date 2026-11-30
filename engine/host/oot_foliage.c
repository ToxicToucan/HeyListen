/* Foliage impostors fade between their atlas views again above 30 fps. Ported from OoT2026-PC-Recomp 505071b10 and Longshot
   3c95873fc (#2736, jackkenney), both GPL-3.0: the game's performance path forces every change of impostor view to finish in one
   update (bit 16 of the foliage quality flags), so whole clusters of leaves changed outline in one frame as branches swayed
   (the Graveyard, Kokiri Forest, Hyrule Field, against the sky). nx2/oot_patches.py (patch_foliage) puts the scene's own bit back
   right after f_80587c80 sets it, before the game picks one, so a scene that asks to skip the fade still does.
   HOS_OOT_FOLIAGE_FADE=0: as before. */
#include <stdlib.h>

int hos_oot_foliage_fade(void) {
    static int on = -1;
    if (on < 0) on = !getenv("HOS_OOT_FOLIAGE_FADE") || atoi(getenv("HOS_OOT_FOLIAGE_FADE")) != 0;
    return on;
}
