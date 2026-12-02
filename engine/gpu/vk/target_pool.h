// Copyright (C) 2026 Sacrappy

// The render target pool's bound by default (vk_texture.cpp pool_cap): a twelfth of what the driver allows the process, from 256 MB
// to 768 MB. OoT makes its transient targets (a 384 x 384 depth target, 1280 x 720, 640 x 360 and 2560 x 1440 ones) at shifted
// offsets of a scratch heap every frame; a dead one is reusable a frame or two after it is let go, once the GPU is done with it, so
// the pool has to hold two or three frames of them. At 256 MB it held less than that at 2560 x 1440: in Castle Town's market at
// night it destroyed ~22,000 images in 100 s for being over its bound and the replay made as many again, two a frame (vkDestroyImage
// and vmaCreateImage ~20 % of the render thread). On a small card a twelfth stays near the old 256 MB.
// (Ported from Longshot 1db4c290, #994.)
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <utility>

namespace mkwvk::target_pool {

inline constexpr uint64_t kMinMB = 256, kMaxMB = 768;
// How long an image waits in the pool for the next target of its shape, in presents (RX_VK_POOL_IDLE). The dead targets come
// back to the pool every present (dead_targets.h), and a shape the game makes every frame is taken again within a present or two.
// One that waits longer is a shape that is not coming back: OoT gives each character near the camera a depth map whose side it
// computes anew every frame (397, 439, 479 ...), each a pool key of its own. At 120 presents those filled the pool to its bound.
inline constexpr uint64_t kIdlePresents = 8;

/// The default bound in MB for a driver allowance of `allowed` bytes (0: not known, the minimum)
inline uint64_t default_mb(uint64_t allowed) {
    if (!allowed) return kMinMB;
    return std::clamp<uint64_t>((allowed >> 20) / 12, kMinMB, kMaxMB);
}

/// Whether an image put into the pool at present `since` has waited too long at present `now`
inline bool idle_out(uint64_t now, uint64_t since, uint64_t idle) { return now - since > idle; }

// ---- (HeyListen, ported from Longshot 0cbccaa38, #2843: RX_VK_TARGET_POOL_HOLD, on unless 0) a shape the game asks for again and again keeps its images in the pool ----
// The idle rule above lets an image go after 8 presents unused, (Longshot's take by size, not in this fork, also gave its memory to another shape.) But the frame's fixed targets (the 384 x 384 depth, the 960 x 540 set, the bloom chain) come back: when the game moves
// its scratch heap they are made new, 10-40 in one present, each a stall. The hold keeps, for a shape asked for in 3 presents
// of the last 128, as many images as one present of those 128 asked for at most, however long they wait, and no take by size
// gets them. A shadow map's side of its own (asked for once) has none and goes as before. The kept images stay inside the
// pool's bound, and VRAM pressure halves or empties the pool as before. (Measured 2026-11-28, before #2705: 4K, market at day,
// 3 runs each: frames over 20 ms 35-43 -> 17-21, new images ~5,300 -> 3,700-3,800)

/// What the pool knows of how often one shape (pool key) was asked for, over a window of `window` presents (RX_VK_TARGET_POOL_HOLD)
struct Demand {
    static constexpr uint64_t kWindow = 128, kPresents = 3;
    uint64_t recent[kPresents] = {};   // (the last presents it was asked for in, a ring)
    uint32_t head = 0, filled = 0;     // (filled: how many of the ring are set, up to kPresents)
    std::deque<std::pair<uint64_t, uint32_t>> peaks;   // (a present and how many were asked for in it: presents rising, counts falling)

    /// A target of the shape is made at present `now` (served by the pool or not)
    void asked(uint64_t now, uint64_t window = kWindow) {
        uint32_t count = 1;
        if (!peaks.empty() && peaks.back().first == now) count += peaks.back().second, peaks.pop_back();
        else recent[head] = now, head = (head + 1) % kPresents, filled += filled < kPresents;
        while (!peaks.empty() && peaks.back().second <= count) peaks.pop_back();
        while (!peaks.empty() && now - peaks.front().first > window) peaks.pop_front();
        peaks.push_back({now, count});
    }
    /// How many of its images the pool keeps at present `now`: the most one present of the window asked for, once the shape was
    /// asked for in kPresents presents of it; else 0
    uint32_t stock(uint64_t now, uint64_t window = kWindow) const {
        const uint64_t oldest = recent[head];   // (the oldest of the last kPresents)
        if (filled < kPresents || now - oldest > window) return 0;
        for (const auto& [at, count] : peaks)   // (the first one inside the window is the largest)
            if (now - at <= window) return count;
        return 0;
    }
    /// Not asked for in the window: forgotten
    bool stale(uint64_t now, uint64_t window = kWindow) const { return peaks.empty() || now - peaks.back().first > window; }
};
/// RX_VK_TARGET_POOL_HOLD: the window in presents (Demand::kWindow unset or 1, 0 off, else that many: at least kPresents)
inline uint64_t hold_window(const char* e) {
    if (!e || !*e) return Demand::kWindow;
    const long long v = atoll(e);
    return v <= 0 ? 0 : v == 1 ? Demand::kWindow : std::max<uint64_t>((uint64_t)v, Demand::kPresents);
}

}  // namespace mkwvk::target_pool
