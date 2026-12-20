// Restyling and decoration: colors, recoloring, rings, particles, the style's own decoration, beat pulses,
// color shifts. All shapes are filled squares (object 211) on three depth layers:
// far silhouettes (B4, back channel), main decoration (B3) and small glowing details.
#include "DesignEngine.hpp"
#include "DesignUtil.hpp"
#include "StyleLibrary.hpp"

#include <cmath>

using namespace geode::prelude;

namespace aimd {

namespace {

struct Channel {
    int id;
    Rgb color;
    bool blending;
    float opacity;
};

constexpr int kZFar = -3;   // B4
constexpr int kZMain = -1;  // B3

std::string colorTrigger(float x, float y, Channel const& ch, float duration) {
    return ObjStr(kObjColorTrigger, x, y)
        .color(ch.color)
        .set(10, duration)
        .setInt(23, ch.id)
        .setInt(17, ch.blending ? 1 : 0)
        .set(35, ch.opacity)
        .groups({kTagDeco})
        .str();
}

std::string pulseTrigger(float x, float y, Rgb color, int channel, float hold, float fadeOut) {
    return ObjStr(kObjPulseTrigger, x, y)
        .color(color)
        .set(45, 0.0)
        .set(46, hold)
        .set(47, fadeOut)
        .setInt(48, 0)
        .setInt(51, channel)
        .setInt(52, 0)
        .groups({kTagDeco})
        .str();
}

// The far silhouettes: a quiet mix of the background and the style color, so they add depth without noise.
Rgb backShapeColor(Plan const& plan) {
    Palette const& c = plan.colors;
    switch (plan.motif) {
        case Motif::Neon: return mixColor(c.bg, Rgb{120, 120, 132}, .3f);
        case Motif::Thorns: return mixColor(c.bg, c.decoA, .38f);
        case Motif::Waves: return mixColor(c.bg, c.ground, .45f);
        case Motif::Crystals: return mixColor(c.bg, c.decoA, .32f);
        default: return mixColor(c.bg, c.decoA, .22f);
    }
}

} // namespace

std::string DesignSession::design(
    Plan const& plan, UndoEntry& undo, std::vector<geode::Ref<GameObject>> const& selection
) {
    calibrate();
    auto speeds = speedMap();

    // ---- which part of the level
    bool section = false;
    float x0 = 0.f;
    float x1 = 0.f;
    if (!selection.empty()) {
        float lo = 1e9f;
        float hi = -1e9f;
        for (auto const& ref : selection) {
            GameObject* obj = ref.data();
            if (!obj) continue;
            float x = strPos(obj).x;
            if (x < lo) lo = x;
            if (x > hi) hi = x;
        }
        if (hi >= lo) {
            section = true;
            x0 = std::max<float>(0.f, lo - 15.f);
            x1 = hi + 15.f;
        }
    }
    if (!section) {
        float end = contentEndX();
        x0 = 0.f;
        x1 = end + 150.f;
        // an (almost) empty level still gets about a minute of decoration
        if (end < 600.f) x1 = std::max<float>(x1, speeds.xAt(60.f));
    }
    float t0 = speeds.timeAt(x0);
    float t1 = speeds.timeAt(x1);
    if (t1 <= t0) t1 = t0 + 1.f;

    if (!undo.restoreDeco) {
        undo.restoreDeco = true;
        undo.decoBefore = decoString();
    }

    // ---- remove the previous AI decoration of this part
    auto deco = collectTagged(kTagDeco);
    std::vector<GameObject*> toRemove;
    if (!section) {
        toRemove = deco;
    }
    else {
        std::unordered_set<int> hitGroups;
        std::unordered_set<GameObject*> chosen;
        for (auto obj : deco) {
            float x = strPos(obj).x;
            if (isTriggerObject(obj)) {
                if (x >= x0 - 45.f && x <= x1) chosen.insert(obj);
                continue;
            }
            if (x >= x0 && x <= x1) chosen.insert(obj);
        }
        for (auto obj : chosen) {
            for (int g : groupsOf(obj)) {
                if (g != kTagDeco && g != kTagGameplay) hitGroups.insert(g);
            }
        }
        // whole ring sets go together
        std::vector<GameObject*> extra;
        for (auto obj : deco) {
            if (chosen.count(obj) || isTriggerObject(obj)) continue;
            for (int g : groupsOf(obj)) {
                if (hitGroups.count(g)) {
                    extra.push_back(obj);
                    break;
                }
            }
        }
        for (auto obj : extra) {
            chosen.insert(obj);
            for (int g : groupsOf(obj)) {
                if (g != kTagDeco && g != kTagGameplay) hitGroups.insert(g);
            }
        }
        // and the rotate triggers that move them
        for (auto obj : deco) {
            if (chosen.count(obj) || obj->m_objectID != kObjRotateTrigger) continue;
            if (hitGroups.count(savedKey(obj, 51))) chosen.insert(obj);
        }
        toRemove.assign(chosen.begin(), chosen.end());
    }
    removeObjects(toRemove);

    // ---- colors
    Palette const& c = plan.colors;
    Rgb const white{255, 255, 255};
    bool darkBg = lumaOf(c.bg) < .35f;
    std::vector<Channel> styleChannels = {
        {kChBlockMain, c.blockMain, false, 1.f},
        {kChBlockDetail, c.blockDetail, false, 1.f},
        {kChSpike, c.spike, false, 1.f},
        {kChDecoA, c.decoA, false, 1.f},
        {kChDecoB, c.decoB, darkBg, 1.f},
        {kChAccent, mixColor(c.decoA, c.decoB, .5f), darkBg, 1.f},
        {kChBackShape, backShapeColor(plan), false, 1.f},
    };
    std::vector<Channel> channels;
    if (plan.levelColors & kColorBG) {
        channels.push_back({kChBG, c.bg, false, 1.f});
        channels.push_back({kChMG, mixColor(c.bg, c.line, .15f), false, 1.f});
        channels.push_back({kChMG2, mixColor(c.bg, c.line, .3f), false, 1.f});
    }
    if (plan.levelColors & kColorGround) {
        channels.push_back({kChGround, c.ground, false, 1.f});
        channels.push_back({kChGround2, scaleColor(c.ground, .8f), false, 1.f});
    }
    if (plan.levelColors & kColorLine) channels.push_back({kChLine, c.line, false, 1.f});
    if (plan.levelColors & kColorObject) channels.push_back({kChObject, c.object, false, 1.f});
    channels.insert(channels.end(), styleChannels.begin(), styleChannels.end());

    std::vector<std::string> parts;
    if (!section) {
        for (auto const& ch : channels) setStartColor(ch.id, ch.color, ch.blending, ch.opacity, &undo);
        // the same colors as triggers at the start, so playtests always show them
        for (size_t i = 0; i < channels.size(); ++i) {
            parts.push_back(colorTrigger(15.f, 330.f + 30.f * static_cast<float>(i), channels[i], 0.f));
        }
    }
    else {
        Rgb main = readStartColor(kChBlockMain, white);
        if (!m_hasLastPlan && main.r == 255 && main.g == 255 && main.b == 255) {
            for (auto const& ch : styleChannels) setStartColor(ch.id, ch.color, ch.blending, ch.opacity, &undo);
        }
        float tx = std::max<float>(15.f, x0 - 30.f);
        for (size_t i = 0; i < channels.size(); ++i) {
            parts.push_back(colorTrigger(tx, 330.f + 30.f * static_cast<float>(i), channels[i], .4f));
        }
    }

    // ---- move existing objects onto the style channels
    int recolored = 0;
    if (plan.recolor || plan.glow != GlowMode::Keep) {
        auto changed = CCArray::create();
        for (auto obj : allObjects()) {
            if (isTriggerObject(obj) || hasGroup(obj, kTagDeco)) continue;
            if (section) {
                float x = strPos(obj).x;
                if (x < x0 || x > x1) continue;
            }
            int type = static_cast<int>(obj->m_objectType);
            int baseChannel = 0;
            bool collides = false;
            if (type == kTypeSolid || type == kTypeSlope) {
                baseChannel = kChBlockMain;
                collides = true;
            }
            else if (type == kTypeHazard || type == kTypeAnimatedHazard) {
                baseChannel = kChSpike;
                collides = true;
            }
            else if (type == kTypeDecoration) {
                baseChannel = kChDecoB;
            }
            else {
                continue;
            }

            ObjectSnap snap{
                geode::Ref<GameObject>(obj),
                obj->m_baseColor ? obj->m_baseColor->m_colorID : 0,
                obj->m_detailColor ? obj->m_detailColor->m_colorID : 0,
                obj->m_hasNoGlow,
            };
            bool touched = false;
            if (plan.recolor) {
                if (obj->m_baseColor) obj->m_baseColor->m_colorID = baseChannel;
                if (obj->m_detailColor) obj->m_detailColor->m_colorID = kChBlockDetail;
                touched = true;
            }
            if (collides && plan.glow != GlowMode::Keep) {
                obj->m_hasNoGlow = plan.glow == GlowMode::Off;
                touched = true;
            }
            if (touched) {
                undo.objects.push_back(std::move(snap));
                changed->addObject(obj);
                ++recolored;
            }
        }
        if (changed->count() > 0) m_editor->updateObjectColors(changed);
    }

    Rng rng(hashString(levelName() + "|" + plan.styleName + "|" + std::to_string(m_undo.size())));
    GroupAlloc groups(usedGroups());
    float const span = x1 - x0;

    // One filled square. zOrder sorts shapes inside a layer; glow makes small details shine.
    int shapeCount = 0;
    auto shape = [&](float px, float py, float rotation, float scale, int channel, int zLayer, int zOrder, bool glow) {
        ObjStr obj(kObjSquare, px, py);
        obj.set(6, rotation).set(32, scale).setInt(21, channel).setInt(22, channel).setInt(24, zLayer);
        if (zOrder != 0) obj.setInt(25, zOrder);
        if (glow) obj.glowFlags();
        else obj.decoFlags();
        obj.groups({kTagDeco});
        parts.push_back(obj.str());
        ++shapeCount;
    };

    // A pointed crystal or tooth: diamonds getting smaller along a tilted axis, each with a lighter facet.
    auto spire = [&](float bx, float by, float tiltDeg, bool down, float s0, int segments, int body, int facet,
                     int zLayer, int zOrder, bool facets, bool tipGlint) {
        float rad = tiltDeg * kPi / 180.f;
        float ax = std::sin(rad);
        float ay = down ? -std::cos(rad) : std::cos(rad);
        float rot = down ? 45.f - tiltDeg : 45.f + tiltDeg;
        float lx = -ay;  // the side the light comes from
        float ly = ax;
        float dist = 0.f;
        float prevHalf = 0.f;
        float tipX = bx;
        float tipY = by;
        for (int k = 0; k < segments; ++k) {
            float s = s0 * (1.f - .2f * static_cast<float>(k));
            if (s < .08f) break;
            float half = 21.2f * s;  // half diagonal of a square turned 45 degrees
            dist = k == 0 ? half * .35f : dist + (prevHalf + half) * .72f;
            float cx = bx + ax * dist;
            float cy = by + ay * dist;
            shape(cx, cy, rot, s, body, zLayer, zOrder, false);
            if (facets) {
                shape(cx + lx * half * .3f + ax * half * .1f, cy + ly * half * .3f + ay * half * .1f,
                    rot, s * .42f, facet, zLayer, zOrder + 1, false);
            }
            prevHalf = half;
            tipX = cx + ax * half * .95f;
            tipY = cy + ay * half * .95f;
        }
        if (tipGlint) shape(tipX, tipY, 45.f, .13f, kChDecoB, zLayer, zOrder + 2, true);
    };

    // ---- spinning circles (nine circles style): a solid outer ring, saw teeth, an inner ring and a core
    int ringSets = 0;
    if (plan.rings > 0) {
        float spacing = std::max<float>(280.f, 1650.f - 135.f * static_cast<float>(plan.rings));
        int count = std::clamp(static_cast<int>(span / spacing), 1, 24);
        float step = span / static_cast<float>(count);
        float duration = (t1 - t0) + 10.f;
        float degPerSec = 360.f * .06f * static_cast<float>(plan.ringSpin);
        float triggerX = std::max<float>(15.f, x0 + 15.f);
        for (int i = 0; i < count; ++i) {
            int gSet = groups.next();
            int gCenter = groups.next();
            int gOuter = groups.next();
            int gInner = groups.next();
            if (!gSet || !gCenter || !gOuter || !gInner) break;

            float cx = x0 + step * (static_cast<float>(i) + .5f) + rng.range(-step * .15f, step * .15f);
            float cy = rng.range(120.f, 200.f);
            float radius = rng.range(52.f, 84.f);
            auto ringPiece = [&](float px, float py, float rotation, float scale, int channel, int zOrder, int g) {
                ObjStr obj(kObjSquare, px, py);
                obj.set(6, rotation).set(32, scale).setInt(21, channel).setInt(22, channel).setInt(24, kZMain);
                if (zOrder != 0) obj.setInt(25, zOrder);
                parts.push_back(obj.decoFlags().groups({kTagDeco, gSet, g}).str());
                ++shapeCount;
            };

            ringPiece(cx, cy, 45.f, .62f, kChAccent, 3, gCenter);
            ringPiece(cx, cy, 45.f, .3f, kChDecoB, 4, gCenter);
            // outer ring: squares close enough to touch
            int outerN = std::clamp(static_cast<int>(2.f * kPi * radius / 7.f), 24, 72);
            for (int k = 0; k < outerN; ++k) {
                float a = 2.f * kPi * static_cast<float>(k) / static_cast<float>(outerN);
                ringPiece(cx + radius * std::cos(a), cy + radius * std::sin(a), -a * 180.f / kPi, .28f,
                    kChDecoA, 1, gOuter);
            }
            // saw teeth just inside it, turning the other way
            float teethR = radius * .78f;
            for (int k = 0; k < 10; ++k) {
                float a = 2.f * kPi * (static_cast<float>(k) + .5f) / 10.f;
                ringPiece(cx + teethR * std::cos(a), cy + teethR * std::sin(a), 45.f - a * 180.f / kPi, .36f,
                    kChDecoB, 2, gInner);
            }
            float innerR = radius * .5f;
            int innerN = std::clamp(static_cast<int>(2.f * kPi * innerR / 6.f), 14, 40);
            for (int k = 0; k < innerN; ++k) {
                float a = 2.f * kPi * static_cast<float>(k) / static_cast<float>(innerN);
                ringPiece(cx + innerR * std::cos(a), cy + innerR * std::sin(a), -a * 180.f / kPi, .22f,
                    kChAccent, 2, gInner);
            }
            // a faint halo far behind every other circle
            if (plan.rings >= 5 && i % 2 == 0) {
                float haloR = radius * 1.5f;
                int haloN = std::clamp(static_cast<int>(2.f * kPi * haloR / 12.f), 24, 60);
                for (int k = 0; k < haloN; ++k) {
                    float a = 2.f * kPi * static_cast<float>(k) / static_cast<float>(haloN);
                    ObjStr obj(kObjSquare, cx + haloR * std::cos(a), cy + haloR * std::sin(a));
                    obj.set(6, -a * 180.f / kPi).set(32, .18).setInt(21, kChBackShape).setInt(22, kChBackShape)
                        .setInt(24, kZFar);
                    parts.push_back(obj.decoFlags().groups({kTagDeco, gSet, gOuter}).str());
                    ++shapeCount;
                }
            }
            if (plan.ringSpin > 0) {
                float dir = (i % 2 == 0) ? 1.f : -1.f;
                float outerDeg = std::round(degPerSec * duration * dir);
                float innerDeg = std::round(-degPerSec * 1.35f * duration * dir);
                float ty = 600.f + 30.f * static_cast<float>(i % 10);
                parts.push_back(ObjStr(kObjRotateTrigger, triggerX, ty)
                    .setInt(51, gOuter).setInt(71, gCenter).set(68, outerDeg).set(10, duration)
                    .groups({kTagDeco}).str());
                parts.push_back(ObjStr(kObjRotateTrigger, triggerX + 30.f, ty)
                    .setInt(51, gInner).setInt(71, gCenter).set(68, innerDeg).set(10, duration)
                    .groups({kTagDeco}).str());
            }
            ++ringSets;
        }
    }

    // ---- particles: dots, with glowing four-point sparkles mixed in
    int particleCount = 0;
    if (plan.particles > 0) {
        particleCount = std::clamp(static_cast<int>(static_cast<float>(plan.particles) * span / 480.f), 6, 420);
        bool sparkly = plan.motif == Motif::Crystals || plan.particles >= 7;
        for (int i = 0; i < particleCount; ++i) {
            float px = rng.range(x0, x1);
            float py = rng.range(20.f, 300.f);
            int channel = rng.uniform() < .7f ? kChDecoB : kChAccent;
            if (sparkly && rng.uniform() < .22f) {
                float s = rng.range(.1f, .16f);
                float arm = 30.f * s * 1.1f;
                shape(px, py, 45.f, s, channel, kZFar, 1, true);
                shape(px + arm, py, 45.f, s * .45f, channel, kZFar, 1, true);
                shape(px - arm, py, 45.f, s * .45f, channel, kZFar, 1, true);
                shape(px, py + arm, 45.f, s * .45f, channel, kZFar, 1, true);
                shape(px, py - arm, 45.f, s * .45f, channel, kZFar, 1, true);
            }
            else {
                shape(px, py, 45.f, rng.range(.08f, .2f), channel, kZFar, 0, false);
            }
        }
    }

    // ---- the style's own decoration
    if (plan.motif != Motif::None && plan.motifAmount > 0) {
        float amount = static_cast<float>(plan.motifAmount);

        if (plan.motif == Motif::Crystals) {
            // far: big crystal silhouettes
            for (float sx = x0 + rng.range(0.f, 200.f); sx < x1; sx += rng.range(240.f, 420.f)) {
                bool down = rng.uniform() < .4f;
                spire(sx, down ? 300.f : 0.f, rng.range(-20.f, 20.f), down, rng.range(1.7f, 2.6f), 3,
                    kChBackShape, kChBackShape, kZFar, -8, false, false);
            }
            // main: clusters on the ground, and hanging from the ceiling
            float spacing = std::max<float>(120.f, 430.f - 30.f * amount);
            int index = 0;
            for (float cx = x0 + rng.range(20.f, spacing); cx < x1; cx += spacing * rng.range(.75f, 1.25f)) {
                bool down = index % 3 == 2;
                float by = down ? 300.f : 0.f;
                float s0 = rng.range(.85f, 1.2f) * (down ? 1.15f : 1.f);
                spire(cx, by, rng.range(-8.f, 8.f), down, s0, 4, kChDecoA, kChDecoB, kZMain, 0, true, true);
                int sides = rng.rangeInt(2, 4);
                for (int s = 0; s < sides; ++s) {
                    float side = s % 2 == 0 ? -1.f : 1.f;
                    float off = side * rng.range(12.f, 30.f);
                    float tilt = side * rng.range(14.f, 36.f);
                    spire(cx + off, by, tilt, down, rng.range(.45f, .75f), 3, kChAccent, kChDecoB, kZMain, -1,
                        true, rng.uniform() < .3f);
                }
                ++index;
            }
            // floating crystals
            int floating = static_cast<int>(amount * span / 1700.f);
            for (int i = 0; i < floating; ++i) {
                float fx = rng.range(x0, x1);
                float fy = rng.range(70.f, 230.f);
                bool down = rng.uniform() < .5f;
                spire(fx, fy, rng.range(-30.f, 30.f), down, rng.range(.25f, .45f), 2, kChDecoA, kChDecoB, kZMain, 0,
                    true, true);
            }
        }
        else if (plan.motif == Motif::Thorns) {
            // grinder teeth along the ground and the ceiling, each with a bright edge
            for (float sx = x0; sx < x1; sx += 300.f) {
                for (int edge = 0; edge < 2; ++edge) {
                    if (rng.uniform() * 10.f >= amount) continue;
                    bool down = edge == 1;
                    float ey = down ? 300.f : 0.f;
                    for (float tx = sx + 15.f; tx < sx + 300.f && tx < x1; tx += 30.f) {
                        spire(tx, ey, rng.range(-6.f, 6.f), down, rng.range(.6f, 1.f), 2,
                            down ? kChAccent : kChDecoA, kChDecoB, kZMain, 0, true, false);
                    }
                }
            }
            // meat hooks on chains, far behind
            float hookGap = std::max<float>(200.f, 700.f - 45.f * amount);
            for (float hx = x0 + rng.range(40.f, hookGap); hx < x1; hx += hookGap * rng.range(.7f, 1.3f)) {
                float length = rng.range(50.f, 150.f);
                for (float d = 0.f; d < length; d += 6.f) {
                    shape(hx, 300.f - d, 0.f, .16f, kChBackShape, kZFar, -6, false);
                }
                float hy = 300.f - length;
                shape(hx, hy - 6.f, 45.f, .42f, kChBackShape, kZFar, -6, false);
                shape(hx + 8.f, hy - 14.f, 45.f, .24f, kChBackShape, kZFar, -6, false);
            }
            // blood dripping from the ceiling
            int drips = static_cast<int>(amount * span / 1500.f);
            for (int i = 0; i < drips; ++i) {
                float dx = rng.range(x0, x1);
                int len = rng.rangeInt(3, 11);
                for (int k = 0; k < len; ++k) {
                    shape(dx, 290.f - 5.f * static_cast<float>(k), 0.f, .17f, kChDecoB, kZMain, 1, false);
                }
                shape(dx, 286.f - 5.f * static_cast<float>(len), 45.f, .3f, kChDecoB, kZMain, 1, false);
            }
        }
        else if (plan.motif == Motif::Waves) {
            // flowing water: up to three wave lines, the lowest one filled in below
            int layers = plan.motifAmount >= 8 ? 3 : (plan.motifAmount >= 4 ? 2 : 1);
            float const bases[3] = {60.f, 150.f, 235.f};
            int const waveChannels[3] = {kChDecoA, kChAccent, kChDecoB};
            float const gap = 12.f;
            for (int l = 0; l < layers; ++l) {
                float wavelength = rng.range(260.f, 420.f);
                float amp = rng.range(14.f, 28.f);
                float phase = rng.range(0.f, 2.f * kPi);
                float freq = 2.f * kPi / wavelength;
                int stepIndex = 0;
                for (float wx = x0; wx < x1; wx += gap, ++stepIndex) {
                    float wy = bases[l] + amp * std::sin(freq * wx + phase);
                    float slope = amp * freq * std::cos(freq * wx + phase);
                    shape(wx, wy, -std::atan(slope) * 180.f / kPi, .45f, waveChannels[l], l == 0 ? kZFar : kZMain,
                        2, false);
                    if (l == 0 && stepIndex % 2 == 0) {
                        // water body under the lowest wave
                        for (float fy = wy - 22.f; fy > -10.f; fy -= 24.f) {
                            shape(wx, fy, 0.f, .8f, kChBackShape, kZFar, -6, false);
                        }
                    }
                    else if (l == layers - 1 && rng.uniform() < .08f) {
                        // foam on the top wave
                        shape(wx + rng.range(-6.f, 6.f), wy + rng.range(10.f, 18.f), 45.f, rng.range(.1f, .18f),
                            kChDecoB, kZMain, 3, true);
                    }
                }
            }
        }
        else if (plan.motif == Motif::Neon) {
            // far: dark pillars like a ruined hall
            for (float px = x0 + rng.range(0.f, 300.f); px < x1; px += rng.range(260.f, 520.f)) {
                float height = rng.range(120.f, 300.f);
                float width = rng.range(1.f, 1.6f);
                for (float py = 21.f * width; py < height; py += 40.f * width) {
                    shape(px, py, 0.f, width * 1.4f, kChBackShape, kZFar, -8, false);
                }
            }
            // glowing beams, mostly red with some white, sometimes crossed
            float spacing = std::max<float>(160.f, 900.f - 70.f * amount);
            float const angles[5] = {0.f, 30.f, -30.f, 60.f, -60.f};
            int beam = 0;
            for (float bx = x0 + rng.range(20.f, spacing); bx < x1; bx += spacing * rng.range(.7f, 1.3f)) {
                int lines = rng.uniform() < .3f ? 2 : 1;
                float by = rng.range(50.f, 240.f);
                float length = rng.range(100.f, 260.f);
                float first = angles[rng.rangeInt(0, 4)];
                for (int ln = 0; ln < lines; ++ln) {
                    float angle = ln == 0 ? first : -first + (first == 0.f ? 90.f : 0.f);
                    float rad = angle * kPi / 180.f;
                    int channel = (beam + ln) % 3 == 2 ? kChDecoB : kChDecoA;
                    int dots = static_cast<int>(length / 4.f);
                    for (int d = 0; d <= dots; ++d) {
                        float t = static_cast<float>(d) * 4.f - length / 2.f;
                        shape(bx + t * std::cos(rad), by + t * std::sin(rad), -angle, .15f, channel, kZMain, 1, true);
                    }
                }
                ++beam;
            }
        }
    }

    // ---- flashes on the beat
    int pulseCount = 0;
    if (plan.beatPulse > 0) {
        int bpm = plan.bpm > 0 ? plan.bpm : settingBpm();
        float beat = 60.f / static_cast<float>(bpm);
        float interval = plan.beatPulse <= 3 ? beat * 2.f : beat;
        float offset = settingBeatOffset();
        float fadeOut = std::min<float>(interval * .85f, .12f + .035f * static_cast<float>(plan.beatPulse));
        Rgb bgFlash = mixColor(c.bg, c.pulse, .25f + .06f * static_cast<float>(plan.beatPulse));
        Rgb decoFlash = mixColor(c.decoA, white, .5f);
        Rgb sparkFlash = mixColor(c.decoB, white, .7f);
        Rgb blockFlash = mixColor(c.blockMain, white, .5f);
        float first = offset;
        if (t0 > offset) first = offset + std::ceil((t0 - offset) / interval) * interval;
        int beatIndex = 0;
        for (float t = first; t < t1 && beatIndex < 900; t += interval, ++beatIndex) {
            float px = speeds.xAt(t);
            parts.push_back(pulseTrigger(px, 450.f, bgFlash, kChBG, .03f, fadeOut));
            ++pulseCount;
            if (plan.beatPulse >= 4) {
                parts.push_back(pulseTrigger(px, 480.f, decoFlash, kChDecoA, .03f, fadeOut));
                ++pulseCount;
            }
            if (plan.beatPulse >= 6) {
                parts.push_back(pulseTrigger(px, 510.f, sparkFlash, kChDecoB, .02f, fadeOut));
                ++pulseCount;
            }
            if (plan.beatPulse >= 8 && beatIndex % 2 == 0) {
                parts.push_back(pulseTrigger(px, 540.f, blockFlash, kChBlockMain, .03f, fadeOut));
                ++pulseCount;
            }
        }
    }

    // ---- color changes over time
    int shiftCount = 0;
    if (plan.colorShift > 0 || plan.rainbow) {
        int n = plan.rainbow ? std::max<int>(6, plan.colorShift * 2) : plan.colorShift * 2;
        float dt = (t1 - t0) / static_cast<float>(n + 1);
        float duration = std::min<float>(dt * .5f, 1.5f);
        for (int k = 0; k < n; ++k) {
            float px = speeds.xAt(t0 + dt * static_cast<float>(k + 1));
            std::vector<Channel> shift;
            if (plan.rainbow) {
                float hue = 47.f * static_cast<float>(k + 1);
                shift = {
                    {kChBlockMain, rotateHue(c.blockMain, hue), false, 1.f},
                    {kChBG, rotateHue(c.bg, hue), false, 1.f},
                    {kChDecoA, rotateHue(c.decoA, hue), false, 1.f},
                    {kChLine, rotateHue(c.line, hue), false, 1.f},
                };
            }
            else if (k % 2 == 0) {
                shift = {
                    {kChBG, mixColor(c.bg, rotateHue(c.pulse, 30.f), .45f), false, 1.f},
                    {kChDecoA, rotateHue(c.decoA, 28.f), false, 1.f},
                    {kChLine, rotateHue(c.line, 28.f), false, 1.f},
                };
            }
            else {
                shift = {
                    {kChBG, c.bg, false, 1.f},
                    {kChDecoA, c.decoA, false, 1.f},
                    {kChLine, c.line, false, 1.f},
                };
            }
            for (size_t j = 0; j < shift.size(); ++j) {
                parts.push_back(colorTrigger(px, 570.f + 30.f * static_cast<float>(j), shift[j], duration));
            }
            ++shiftCount;
        }
    }

    createFromString(joinParts(parts, ";"), true);

    std::vector<std::string> bits;
    if (recolored > 0) bits.push_back("recolored " + std::to_string(recolored) + " objects");
    if (ringSets > 0) bits.push_back(std::to_string(ringSets) + " circle sets");
    if (particleCount > 0) bits.push_back(std::to_string(particleCount) + " particles");
    if (shapeCount > 0) bits.push_back(std::to_string(shapeCount) + " decoration pieces");
    if (pulseCount > 0) bits.push_back(std::to_string(pulseCount) + " beat pulses");
    if (shiftCount > 0) bits.push_back(std::to_string(shiftCount) + " color shifts");
    std::string text = std::string("Done (") + (section ? "selected part" : "whole level") + "): " + plan.styleName;
    if (!bits.empty()) text += " - " + joinParts(bits, ", ");
    return text;
}

} // namespace aimd
