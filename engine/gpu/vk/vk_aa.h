// (fork, 2026-11-26) Adapted from Triforce ecb4d5cc9 (v0.8.3), gpu/vk/vk_aa.h, GPL-3.0-or-later, git.triforceproject.com/triforce/source;
// credit to the Triforce developers. What differs: no Anti-aliasing row in this fork. The choice is Evil HD's (SMAA Ultra while the
// Graphics row is on, the game's own SMAA while it is off: aa_rows.h choice), and under DLSS, DLAA or FSR the game's own SMAA runs as
// before. Evil HD's ambient occlusion and light shafts are not run from here (Triforce's ao_after, shafts_after): this fork runs
// them before the upscaler's engine (vk_temporal.cpp evil_before_engine).
//
// (Triforce) What runs in place of the game's own SMAA (vk_aa.cpp). The game smooths the 3D's edges with SMAA in three compute
// passes after its tone mapping (aa_rows.h says which programs and how they are told). With the game's own in effect nothing here
// records anything, and a dispatch costs a comparison. With Off, FXAA or SMAA Ultra the game's edge and weight passes are left out
// and its composition (vk_draw.cpp aa_stand_in) replaced by one of the passes here, which read the picture the game's pass samples
// and write the words it would have written: Off stores the picture as it is, FXAA smooths it first (shaders/aa_post.comp), SMAA
// Ultra runs the SMAA reference implementation at its Ultra preset (shaders/smaa_*.comp, with third_party/smaa's source and lookup
// textures).
//
// RX_VK_AA=<0..3>: the choice for the run, over Evil HD (0 the game's, 1 off, 2 FXAA, 3 SMAA Ultra), also under an upscaler.
// RX_VK_AA_KEEP=1: the game's edge and weight passes always run (their cost stays; a test's switch).
#pragma once

#include <cstdint>

#include "vk_internal.h"

namespace mkwvk {

/// What is in effect for the frame being recorded (aa_rows.h GAME, OFF, FXAA, SMAA): Evil HD's choice or RX_VK_AA, and the
/// game's own while an upscaler with its own anti-aliasing draws. Taken once a frame, so the passes of one frame agree
int aa_mode();
/// RX_VK_AA's number when it names a choice for this run, -1 unset
int aa_env_choice();
/// false while the choice is the game's own and nothing of an earlier choice is left to free: the frame is then drawn as
/// before, and its dispatches ask nothing more than this
bool aa_asked();
/// Every compute dispatch asks, before anything of it is recorded (key: its program's): true for the game's edge and weight
/// passes while they are left out (aa_rows.h leave_out)
bool aa_leave_out(uint64_t key);
/// The game's composition replaced: mode's pass from src (the picture as the game's pass samples it) into dst (an R32_UINT
/// storage view of its target), w x h, both GENERAL. Recorded outside a pass, after the barrier that orders the dispatch;
/// the caller says the bind point's descriptors are gone. false: nothing recorded (its pipelines could not be made)
bool aa_record(VkCommandBuffer cmd, int mode, VkImageView src, VkImageView dst, uint32_t w, uint32_t h);
/// What became of a composition while a choice was in effect: replaced, or left to the game (why: for the log, the first
/// time and when it changes)
void aa_composed(bool replaced, const char* why);
/// aa_rows.h QUIET, REPLACED, MISSING
int aa_state();

} // namespace mkwvk
