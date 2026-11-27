"""(fork, 2026-11-25) Evil HD part 1, adapted from Triforce ecb4d5cc9 (GPL-3.0-or-later; credit Triforce): host/evil_hd.h's rule
compiled alone (no game), and host/evil_hd.c / host/nn_vi.c read for the wiring.

- Off unless HOS_EVIL_HD=1 (no row in this fork): the factor is 1 and the game's eight distances stay exactly as they are.
- HOS_EVIL_HD_DIST: 1 to 4, anything else the default 4.
- At 4x the ornaments stop at 75 m and the shoot leaves at 70 m (Triforce: farther, they flicker), and (Triforce v0.8.4) the
  undergrowth at 80 and 120 m (it popped above 2x); the others take the whole factor.
- Written bytes are recognised by the low trees' distance (no cap), so a capped write is still known.
- Bytes that are not the game's (another version) are not known and are left alone.

    python -I -B tests/test_evil_hd_rule.py [--cxx g++]
"""
import argparse
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

RULES = r'''
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "evil_hd.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL:%d %s\n", __LINE__, #x); std::exit(1); } } while (0)
int main() {
    CHECK(evil_hd_factor(0, nullptr, nullptr) == 1.0f);
    CHECK(evil_hd_factor(0, "0", "4") == 1.0f);
    CHECK(evil_hd_factor(0, "1", nullptr) == 4.0f);
    CHECK(evil_hd_factor(0, "1", "2.5") == 2.5f);
    CHECK(evil_hd_factor(0, "1", "5") == 4.0f);
    CHECK(evil_hd_factor(0, "1", "0.5") == 4.0f);
    CHECK(evil_hd_factor(0, "1", "x") == 4.0f);
    float out[EVIL_HD_FOLIAGE_COUNT];
    evil_hd_foliage(1.0f, out);
    for (int i = 0; i < EVIL_HD_FOLIAGE_COUNT; i++) CHECK(out[i] == evil_hd_foliage_game[i]);
    CHECK(evil_hd_foliage_known(out));
    evil_hd_foliage(4.0f, out);
    const float want4[EVIL_HD_FOLIAGE_COUNT] = {80, 120, 75, 70, 160, 540, 40, 180};
    for (int i = 0; i < EVIL_HD_FOLIAGE_COUNT; i++) CHECK(std::fabs(out[i] - want4[i]) < 1e-3f);
    CHECK(evil_hd_foliage_known(out));
    evil_hd_foliage(1.5f, out);
    CHECK(out[0] == 60.0f && out[1] == 90.0f && evil_hd_foliage_known(out));
    for (float f = 1.0f; f <= 4.0f; f += 0.25f) { evil_hd_foliage(f, out); CHECK(evil_hd_foliage_known(out)); }
    float other[EVIL_HD_FOLIAGE_COUNT] = {40, 60, 35, 30, 40, 136, 10, 45};
    CHECK(!evil_hd_foliage_known(other));
    CHECK(EVIL_HD_FOLIAGE_DEFAULTS == 0x83f0fd38ULL);
    std::printf("PASS: Evil HD part 1's rule: off by default, 1..4, the caps (v0.8.4), unknown bytes left alone\n");
}
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cxx", default="g++")
    a = ap.parse_args()
    with tempfile.TemporaryDirectory() as t:
        src, exe = Path(t) / "r.cpp", Path(t) / "r.exe"
        src.write_text(RULES, encoding="utf-8")
        subprocess.run([a.cxx, "-std=c++17", "-I", str(ROOT / "host"), str(src), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
    c = (ROOT / "host" / "evil_hd.c").read_text(encoding="utf-8")
    assert "evil_hd_factor(rx_option(HL_OPT_EVIL_HD, 0)" in c, "the row's answer decides"
    assert "static float applied = 1.0f;" in c and "if (f == applied || refused) return;" in c, "off writes nothing"
    assert c.index("evil_hd_foliage_known(have)") < c.index("memcpy(GP(EVIL_HD_FOLIAGE_DEFAULTS)"), "the bytes are checked before the write"
    vi = (ROOT / "host" / "nn_vi.c").read_text(encoding="utf-8")
    assert "hos_evil_hd_tick();" in vi, "nn_vi.c calls it on each present"
    vk = ROOT / "gpu" / "vk"
    menu = (vk / "vk_menu.cpp").read_text(encoding="utf-8")
    assert '{TAB_GRAPHICS, "Evil HD", &opts.evil_hd, 0, 1, 1, tx_onoff,' in menu, "the Graphics row (saved as evil_hd)"
    assert 'getenv("HOS_EVIL_HD")' in menu and "return opts.evil_hd != 0;" in menu, "HOS_EVIL_HD over the row"
    assert "int evil_hd = 0;" in (vk / "vk_menu.h").read_text(encoding="utf-8"), "off by default"
    assert "if (id == HL_OPT_EVIL_HD) return evil_hd_now();" in (vk / "vk_replay.cpp").read_text(encoding="utf-8")
    assert "#define HL_OPT_EVIL_HD 125" in (vk / "vk_opt_ids.h").read_text(encoding="utf-8")
    assert "return asked ? n : evil_hd_now() ? 16u : n;" in (vk / "vk_draw.cpp").read_text(encoding="utf-8"), "16x with the row"
    print("PASS: the Evil HD row (off by default, HOS_EVIL_HD over it): 16x filtering and the foliage, checked before the write")


if __name__ == "__main__":
    main()
