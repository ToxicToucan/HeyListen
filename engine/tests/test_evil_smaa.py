"""(fork, 2026-11-26) Evil HD's SMAA Ultra, adapted from Triforce ecb4d5cc9 (v0.8.3; gpu/vk/vk_aa.cpp, aa_rows.h, vk_draw.cpp
aa_stand_in, shaders/smaa_*.comp; GPL-3.0-or-later, git.triforceproject.com/triforce/source; credit to the Triforce developers).
gpu/vk/aa_rows.h's rule compiled alone (no game), and the wiring read from the sources:

- The game's own SMAA unless Evil HD is on (SMAA Ultra) or RX_VK_AA=<0..3> is set for the run.
- Under DLSS, DLAA or FSR the game's own SMAA runs as before (Triforce leaves it out there; this fork does not).
- The game's three programs by their keys; the composition's two ends found among its bindings, nothing guessed.
- The edge and weight passes are left out only after a composition was replaced, never with RX_VK_AA_KEEP=1.
- Ambient occlusion and light shafts from vk_aa.cpp with no upscaler (Triforce's); under an upscaler vk_temporal.cpp evil_before_engine.
- SMAA's source and lookup tables are the bytes Triforce names (sha256), and every adapted file carries the credit.

    python -I -B tests/test_evil_smaa.py [--cxx g++]
"""
import argparse
import hashlib
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VK = ROOT / "gpu" / "vk"

RULES = r'''
#include <cstdio>
#include <cstdlib>
#include "aa_rows.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL:%d %s\n", __LINE__, #x); std::exit(1); } } while (0)
using namespace mkwvk;
namespace ar = mkwvk::aa_rows;
int main() {
    // (the choice: Evil HD's, RX_VK_AA over it)
    CHECK(ar::choice(0, -1) == ar::GAME);
    CHECK(ar::choice(1, -1) == ar::SMAA);
    CHECK(ar::choice(0, 3) == ar::SMAA);
    CHECK(ar::choice(1, 0) == ar::GAME);
    CHECK(ar::choice(1, 2) == ar::FXAA);
    CHECK(ar::choice(1, 9) == ar::GAME);
    // (an upscaler with its own anti-aliasing: the game's own as before; the row's Off and the game's network: the choice)
    CHECK(ar::effective(ar::SMAA, upscaler_rows::GAME) == ar::SMAA);
    for (int u : {upscaler_rows::DLSS, upscaler_rows::DLAA, upscaler_rows::FSR3, upscaler_rows::FSR4, upscaler_rows::FSR4_AA}) {
        CHECK(ar::effective(ar::SMAA, u) == ar::GAME);
        CHECK(ar::effective(ar::GAME, u) == ar::GAME);
        CHECK(ar::effective(ar::SMAA, u, true) == ar::SMAA);
    }
    CHECK(ar::effective(ar::SMAA, upscaler_rows::OFF) == ar::GAME);   // (OFF never reaches aa_mode: temporal_mode is GAME then)
    // (the keys)
    CHECK(ar::role(0x26fe0c70ab9fc547ull) == ar::EDGES);
    CHECK(ar::role(0x685adb41edc19de7ull) == ar::WEIGHTS);
    CHECK(ar::role(0x6637ac1d052d22d4ull) == ar::COMPOSE);
    CHECK(ar::role(0x1234ull) == ar::NONE);
    // (leave_out: only after a replaced composition, never with keep, never with the game's own)
    CHECK(ar::leave_out(ar::EDGES, ar::SMAA, true, false));
    CHECK(ar::leave_out(ar::WEIGHTS, ar::SMAA, true, false));
    CHECK(!ar::leave_out(ar::COMPOSE, ar::SMAA, true, false));
    CHECK(!ar::leave_out(ar::EDGES, ar::SMAA, false, false));
    CHECK(!ar::leave_out(ar::EDGES, ar::SMAA, true, true));
    CHECK(!ar::leave_out(ar::EDGES, ar::GAME, true, false));
    // (the composition's ends: picture and target of one size, the weights read as integers)
    ar::Bound tex[3], img[1];
    tex[0] = {1, ar::R11, 1920, 1080, true, false, false};    // (the tone mapped picture)
    tex[1] = {2, ar::OTHER, 1920, 1080, true, false, true};   // (the weights)
    img[0] = {3, ar::R11, 1920, 1080, true, true, true};      // (the target, integer words)
    ar::Ends e = ar::compose_ends(tex, 2, img, 1);
    CHECK(!e.why && e.src == 0 && e.dst == 0);
    tex[2] = {4, ar::R11, 1920, 1080, true, false, false};   // (two pictures of its size: not guessed)
    e = ar::compose_ends(tex, 3, img, 1);
    CHECK(e.why && e.src < 0 && e.dst < 0);
    img[0].integer = false;
    e = ar::compose_ends(tex, 2, img, 1);
    CHECK(e.why && e.dst < 0);
    // (Track: the edge passes run again after a composition left to the game, and from a new choice's first frame)
    ar::Track t;
    t.begin(1, ar::SMAA);
    CHECK(!t.last_replaced);
    t.composed(1, true);
    CHECK(t.last_replaced && t.state == ar::REPLACED);
    t.begin(2, ar::GAME);
    CHECK(!t.last_replaced && t.state == ar::QUIET);
    t.begin(3, ar::SMAA);
    CHECK(!t.begin(3 + ar::kMissingFrames - 1, ar::SMAA));
    CHECK(t.begin(3 + ar::kMissingFrames, ar::SMAA) && t.state == ar::MISSING);
    std::printf("PASS: Evil HD's SMAA rule: off unless Evil HD or RX_VK_AA, the game's own under DLSS/FSR, the three keys, the ends\n");
}
'''

CREDIT = "Adapted from Triforce ecb4d5cc9 (v0.8.3)"


def table_bytes(path):
    text = path.read_text(encoding="utf-8")
    body = text[text.index("[] = {") + 6:]
    body = body[:body.index("}")]
    return bytes(int(v) for v in re.findall(r"\d+", body))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cxx", default="g++")
    a = ap.parse_args()
    with tempfile.TemporaryDirectory() as t:
        src, exe = Path(t) / "r.cpp", Path(t) / "r.exe"
        src.write_text(RULES, encoding="utf-8")
        subprocess.run([a.cxx, "-std=c++20", "-I", str(VK), str(src), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

    aa = (VK / "vk_aa.cpp").read_text(encoding="utf-8")
    code = "\n".join(line.split("//")[0] for line in aa.splitlines())   # (the code without its comments)
    assert "ar::choice(evil_hd_now(), env_choice())" in aa, "the choice is Evil HD's, RX_VK_AA over it"
    assert "ar::effective(choice_now(), upscaler_now(), env_choice() >= 0)" in aa, "the upscaler rule decides the frame's mode"
    assert "n64_" not in code, "vk_aa.cpp: N64 Classic is Triforce's, not this fork's"
    # (fork, 11-26: Triforce's occlusion and shafts in the composition with no upscaler, after both of its stores)
    assert code.count("if (evil_hd_now()) ao_after(s, cmd, src, dst, w, h);") == 2, "ao_after after the store and after SMAA's blend"
    assert "temporal_ao_camera(w, h, &cam)" in code and "P_SHAFTS" in code, "the occlusion from the scene's camera, then the shafts"
    assert "extern_guarded_compute(VK_NULL_HANDLE" in aa, "the pipelines through the guarded creation"

    draw = (VK / "vk_draw.cpp").read_text(encoding="utf-8")
    i_ready = draw.index("if (!cp || !cp->ready.load(std::memory_order_acquire) || cp->failed) SKIP_HERE();")
    i_leave = draw.index("if (aa_leave_out(cp->key)) return;")
    i_hdr = draw.index("hdr_find_dispatch(s, cp->key);")
    assert i_ready < i_leave < i_hdr, "the edge and weight passes are left out right after the program is known ready"
    i_taau = draw.index("if (taau_stand_in(cmd, s, p)) return framegen_hud_before")
    i_aa = draw.index("if (aa_stand_in(cmd, s, p)) return void(st_dispatches++);")
    i_pipe = draw.index("const VkPipeline pipe = cpipe();", i_aa - 400)
    assert i_taau < i_aa < i_pipe, "the composition's stand-in comes after the upscalers' and before the game's own pipeline"
    assert "aa_rows::role(p.key) != aa_rows::COMPOSE;" in draw, "the composition is never left without its barrier"
    stand = draw[draw.index("bool aa_stand_in("):]
    stand = stand[:stand.index("\n}\n")]
    assert "if (done) descriptors_disturbed();" in stand, "the program's descriptors pushed again after the stand-in"
    assert "VK_FORMAT_R32_UINT, &out, &level)" in stand, "the target written as raw words"

    smaa = ROOT / "third_party" / "smaa"
    assert hashlib.sha256((smaa / "SMAA.hlsl").read_bytes()).hexdigest() == \
        "fafdaa26c30ee6c12c2610c3093d7109f9df99207f23fcf9e215b6516296aafd", "SMAA.hlsl as Triforce has it, unmodified"
    assert hashlib.sha256(table_bytes(smaa / "AreaTex.h")).hexdigest() == \
        "35065cef2a02cabcad711d6bf430239ae64e27d71c4e4fa06f29cce2c992f0d2", "AreaTex.h's bytes"
    assert hashlib.sha256(table_bytes(smaa / "SearchTex.h")).hexdigest() == \
        "3694eae5e9d44b8ebb4415a13f8c7b94dc08a2fc86658434d771c4610fe5744d", "SearchTex.h's bytes"

    sh = VK / "shaders"
    adapted = [VK / "vk_aa.cpp", VK / "vk_aa.h", VK / "aa_rows.h", smaa / "AreaTex.h", smaa / "SearchTex.h"] + \
              [sh / n for n in ("aa_common.glsl", "aa_fxaa.glsl", "aa_post.comp", "smaa_setup.glsl", "smaa_luma.comp",
                                "smaa_edge.comp", "smaa_weight.comp", "smaa_blend.comp")]
    for f in adapted:
        head = f.read_text(encoding="utf-8")[:400]
        assert CREDIT in head and "credit to the Triforce developers" in head, f"{f.name}: Triforce's credit at the top"
    for n in ("aa_post", "smaa_luma", "smaa_edge", "smaa_weight", "smaa_blend"):
        spv = (sh / f"{n}_comp_spv.h").read_text(encoding="utf-8")
        assert f"{n.upper()}_COMP_SPV[]" in spv and "0x07230203" in spv, f"{n}_comp_spv.h: compiled SPIR-V"
    print("PASS: Evil HD's SMAA wiring: the hooks in vk_draw.cpp, AO in the composition, SMAA's bytes, the credit")


if __name__ == "__main__":
    main()
