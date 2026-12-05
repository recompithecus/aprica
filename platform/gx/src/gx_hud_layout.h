#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include "gx_window_layout.h"
#include "sms_gx/gx_menu_layout.h"
#include "sms_gx/gx_radar_layout.h"

namespace gx {
enum class HudPosition { Centre, Horizontal, Screen };
// GMSE01 game_6.szs / standard_1.blo. Identify the group at rest by
// its pane tag, not by the animated position of a digit or its parent.

constexpr Dock hudDock(uint32_t tag) {
    switch (tag) {
    case 'c_0': case 's_0': case 'd_0': return Dock::TopLeft;
    case 'm_0': return Dock::Top;
    case 'l_0': return Dock::TopRight;
    case 'he_0': case 'he_w': case 'he_2': return Dock::Right;
    case 'b_0': case 'r_0': case 't_0': return Dock::BottomLeft;
    case 'te_0': return Dock::Bottom; // ticker window, scrolling text and scissor
    case 'w_0': case 'j_t0': return Dock::BottomRight;
    default: return Dock::None;
    }
}
constexpr Dock menuDock(MenuScreen screen, unsigned tag) {
    switch (screen) {
    case MenuScreen::Pause: return tag == 'brek' ? Dock::Bottom : Dock::None;
    case MenuScreen::Load: return tag == 'w_0' ? Dock::Top : tag == 'w_11' ? Dock::Bottom : Dock::None;
    case MenuScreen::Option: return tag == 'w_0' ? Dock::Top : Dock::None;
    case MenuScreen::Episode:
        if (tag == 'msk1') return Dock::TopBand;
        if (tag == 'msk2') return Dock::BottomBand;
        if (tag == 'map' || tag == 'bi_0' || tag == 'rc_0' || tag == 'pi_0' || tag == 'mm_0' ||
            tag == 'sr_0' || tag == 'mo_0' || tag == 'mr_0') return Dock::Top;
        return Dock::None;
    default: return Dock::None;
    }
}
// In the EFB, vertical gain adds headroom inside the 448 displayed
// lines. Return offsets in EFB units after the reference art is scaled.
struct HudLayout { float xOffset, yScale, yOffset, xScale = 1; };
constexpr float hudFrameWidth = 640, hudFrameHeight = 448;
constexpr float hudCanvasWidth = 600, hudCanvasHeight = 480;
constexpr HudLayout hudLayout(int width, float tall, Dock dock) {
    const float padX = (width - hudFrameWidth) / 2;
    const float sy = 1 / tall;
    const float padY = hudFrameHeight / 2 * (1 - sy);
    switch (dock) {
    case Dock::TopBand: return {0, sy, -padY, width / hudFrameWidth};
    case Dock::BottomBand: return {0, sy, padY, width / hudFrameWidth};
    case Dock::TopLeft: return {0, sy, -padY};
    case Dock::Top: return {padX, sy, -padY};
    case Dock::TopRight: return {2 * padX, sy, -padY};
    case Dock::Right: return {2 * padX, sy, 0};
    case Dock::BottomLeft: return {0, sy, padY};
    case Dock::Bottom: return {padX, sy, padY};
    case Dock::BottomRight: return {2 * padX, sy, padY};
    default: return {padX, sy, 0};
    }
}

// GMSE01's 600 x 480 layout canvas; include health rays, nozzles and Yoshi.
struct HudBounds { float left, top, right, bottom; };
constexpr HudBounds healthBounds{488, 28, 586, 132};
constexpr HudBounds livesBounds{211, 40, 421, 96};
constexpr HudBounds counterBounds{13, 40, 211, 175};
constexpr HudBounds fluddBounds{485, 300, 595, 452};
constexpr float radarMargin = 22, radarTopMargin = 28, radarGap = 6;
constexpr float radarCaptionDepth = 17; // zoom label and shadow
constexpr float maxRadarShare = .16f;

// GMSE01 standard_1.blo resting envelopes, including the native margins.
// Width and depth are layout units (600 x 480). The lanes leave room for
// neighbours even when two different counters are on screen together.
struct MeterSlot { Dock dock; float width, depth, lane, pivotX, pivotY, oppositeDepth; };
constexpr MeterSlot meterSlots[] = {
    {Dock::TopLeft,     211, 174, .34f,   0,   0, 206},
    {Dock::Top,         224,  96, .32f, 320,   0, 160},
    {Dock::TopRight,    100, 125, .34f, 640,   0, 320},
    {Dock::BottomLeft,  283, 103, .26f,   0, 448, 174},
    {Dock::Bottom,      526,  80, .46f, 320, 448, 192},
    {Dock::BottomRight, 107, 160, .27f, 640, 448, 125},
};
constexpr float maxHudShare = .50f;   // union cannot exceed the sum of its six envelopes
constexpr float maxGroupShare = .16f;
constexpr HudLayout sizedHudLayout(int width, float tall, Dock dock, bool twice) {
    const float regionH = tall * 448;
    auto p = hudLayout(width, tall, dock);
    if (!twice) return p;

    const MeterSlot* grow = nullptr;
    float area = 0;
    for (const MeterSlot& slot : meterSlots) {
        const float w = slot.width * 640 / 600, h = slot.depth * 448 / 480;
        // At short heights keep FLUDD's nozzle and Yoshi UI clear of health.
        constexpr float rightDepth = (2 * healthBounds.bottom + 2 * (480 - fluddBounds.top) + 6) * 448 / 480;
        constexpr float fluddDepth = (healthBounds.bottom + 2 * (480 - fluddBounds.top) + 6) * 448 / 480;
        const bool fits = (slot.dock != Dock::TopRight || regionH >= rightDepth) &&
                          (slot.dock != Dock::BottomRight || regionH >= fluddDepth) && 2*w <= slot.lane * width && 2*h + slot.oppositeDepth * 448 / 480 <= regionH &&
                          4*w*h <= maxGroupShare * width * regionH;
        area += (fits ? 4 : 1) * w*h;
        if (fits && dock == slot.dock) grow = &slot;
    }
    if (!grow || area > maxHudShare * width * tall * 448) return p;
    p.xScale = 2;
    p.xOffset -= grow->pivotX;
    p.yOffset += (224-grow->pivotY) * p.yScale;
    p.yScale *= 2;
    return p;
}

// Convert meter envelopes back through the radar's centred projection.
constexpr HudBounds radarSpace(HudBounds box, HudLayout p, int width, float tall) {
    const float dx = (p.xOffset - (width - 640) / 2.f) * 600 / 640;
    const float dy = (p.yOffset * tall) * 480 / 448;
    const float sy = p.yScale * tall;
    return {box.left * p.xScale + dx, (box.top - 240) * sy + 240 + dy,
            box.right * p.xScale + dx, (box.bottom - 240) * sy + 240 + dy};
}

// Coordinates are relative to a centred 600 x 480 projection. Reserve the
// meters' rest envelopes even when invisible, so the radar does not move
// during the health meter's slide. Spend width before shrinking the radar.
inline RadarLayout radarLayout(int width, float tall, RadarPlace::Value place, float radius, bool twice = false) {
    const float dx = (width - hudFrameWidth) * .5f * hudCanvasWidth / hudFrameWidth;
    const float dy = (tall - 1) * hudCanvasHeight / 2;
    const HudBounds safe{-dx + radarMargin, radarTopMargin - dy, hudCanvasWidth + dx - radarMargin, hudCanvasHeight + dy - radarMargin};
    const auto capacity = [](HudBounds lane) {
        return std::max(0.f, std::min(lane.right - lane.left, lane.bottom - lane.top - radarCaptionDepth) / 2);
    };
    const float shareArea = maxRadarShare * (hudCanvasWidth + 2 * dx) * (hudCanvasHeight + 2 * dy);
    radius = std::min(radius, (std::sqrt(radarCaptionDepth * radarCaptionDepth + 4 * shareArea) - radarCaptionDepth) / 4);
    const auto reserve = [&](HudBounds box, Dock dock) {
        return radarSpace(box, sizedHudLayout(width, tall, dock, twice), width, tall);
    };
    const auto health = reserve(healthBounds, Dock::TopRight);
    const auto fludd = reserve(fluddBounds, Dock::BottomRight);
    const auto counters = reserve(counterBounds, Dock::TopLeft);
    const auto lives = reserve(livesBounds, Dock::Top);
    const float top = (twice ? std::max({health.bottom, counters.bottom, lives.bottom}) : counterBounds.bottom - dy) + radarGap;
    const HudBounds rightGap{safe.left, top, safe.right, fludd.top - radarGap};
    HudBounds lane = rightGap;
    if (place == RadarPlace::BottomLeft) {
        // Clear the top-left counters and the red-coin band as well.
        lane = {safe.left, top, fludd.left - radarGap, safe.bottom - 81};
    } else if (place == RadarPlace::Beside) {
        lane = {safe.left, top, std::min(health.left, fludd.left) - radarGap, fludd.top - radarGap};
    } else if (capacity(rightGap) < radius) {
        const HudBounds inset{safe.left, rightGap.top, fludd.left - radarGap, safe.bottom};
        if (capacity(inset) > capacity(rightGap)) lane = inset;
    }
    if (twice && capacity(lane) < radius) {
        // With Double the counters can extend below the top of FLUDD. When
        // that closes the preferred lane, look for a clear rectangle beside
        // the meters instead of collapsing the radar to a zero-radius point.
        const HudBounds meters[] = {health, fludd, counters, lives};
        const float lefts[] = {safe.left, health.right + radarGap, fludd.right + radarGap,
                              counters.right + radarGap, lives.right + radarGap};
        const float rights[] = {safe.right, health.left - radarGap, fludd.left - radarGap,
                               counters.left - radarGap, lives.left - radarGap};
        const float tops[] = {safe.top, health.bottom + radarGap, fludd.bottom + radarGap,
                             counters.bottom + radarGap, lives.bottom + radarGap};
        const float bottoms[] = {safe.bottom, health.top - radarGap, fludd.top - radarGap,
                                counters.top - radarGap, lives.top - radarGap};
        for (float left : lefts) for (float right : rights) {
            if (left < safe.left || right > safe.right || right - left <= 2 * capacity(lane)) continue;
            for (float top : tops) for (float bottom : bottoms) {
                const HudBounds candidate{left, top, right, bottom};
                if (top < safe.top || bottom > safe.bottom || capacity(candidate) <= capacity(lane)) continue;
                const bool blocked = std::any_of(std::begin(meters), std::end(meters), [&](HudBounds m) {
                    return left < m.right && right > m.left && top < m.bottom && bottom > m.top;
                });
                if (!blocked) lane = candidate;
            }
        }
    }
    radius = std::min(radius, capacity(lane));
    return {place == RadarPlace::BottomLeft ? lane.left + radius : lane.right - radius,
            place == RadarPlace::BottomLeft ? lane.bottom - radarCaptionDepth - radius : lane.top + radius, radius};
}
} // namespace gx
