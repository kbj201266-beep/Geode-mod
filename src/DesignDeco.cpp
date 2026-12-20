// Restyling and decoration: colors, recoloring, rings, particles, beat pulses, color shifts.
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
        {kChDecoA, c.decoA, false, .9f},
        {kChDecoB, c.decoB, darkBg, .8f},
        {kChAccent, mixColor(c.decoA, c.decoB, .5f), darkBg, 1.f},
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

    // ---- spinning rings
    int ringSets = 0;
    if (plan.rings > 0) {
        float span = x1 - x0;
        float spacing = std::max<float>(260.f, 1650.f - 135.f * static_cast<float>(plan.rings));
        int count = std::clamp(static_cast<int>(span / spacing), 1, 30);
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
            float cy = rng.range(125.f, 215.f);
            float radius = rng.range(48.f, 80.f);

            parts.push_back(ObjStr(kObjBlock, cx, cy)
                .set(6, 45.0).set(32, .5)
                .setInt(21, kChAccent).setInt(22, kChAccent).setInt(24, -1)
                .decoFlags().groups({kTagDeco, gSet, gCenter}).str());
            for (int k = 0; k < 20; ++k) {
                float a = 2.f * kPi * static_cast<float>(k) / 20.f;
                parts.push_back(ObjStr(kObjBlock, cx + radius * std::cos(a), cy + radius * std::sin(a))
                    .set(6, -a * 180.f / kPi).set(32, .3)
                    .setInt(21, kChDecoA).setInt(22, kChDecoA).setInt(24, -1)
                    .decoFlags().groups({kTagDeco, gSet, gOuter}).str());
            }
            float inner = radius * .56f;
            for (int k = 0; k < 12; ++k) {
                float a = 2.f * kPi * (static_cast<float>(k) + .5f) / 12.f;
                parts.push_back(ObjStr(kObjBlock, cx + inner * std::cos(a), cy + inner * std::sin(a))
                    .set(6, -a * 180.f / kPi).set(32, .24)
                    .setInt(21, kChDecoB).setInt(22, kChDecoB).setInt(24, -1)
                    .decoFlags().groups({kTagDeco, gSet, gInner}).str());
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

    // ---- background particles
    int particleCount = 0;
    if (plan.particles > 0) {
        particleCount = std::clamp(static_cast<int>(static_cast<float>(plan.particles) * (x1 - x0) / 520.f), 4, 400);
        for (int i = 0; i < particleCount; ++i) {
            float px = rng.range(x0, x1);
            float py = rng.range(10.f, 330.f);
            float scale = rng.range(.1f, .24f);
            parts.push_back(ObjStr(kObjBlock, px, py)
                .set(6, 45.0).set(32, scale)
                .setInt(21, kChDecoB).setInt(22, kChDecoB).setInt(24, -3)
                .decoFlags().groups({kTagDeco}).str());
        }
    }

    // ---- the style's own decoration: grinder teeth, water waves, crystals or neon beams
    int motifCount = 0;
    if (plan.motif != Motif::None && plan.motifAmount > 0) {
        float amount = static_cast<float>(plan.motifAmount);
        auto addShape = [&](float px, float py, float rotation, float scale, int channel, int zLayer) {
            parts.push_back(ObjStr(kObjBlock, px, py)
                .set(6, rotation).set(32, scale)
                .setInt(21, channel).setInt(22, channel).setInt(24, zLayer)
                .decoFlags().groups({kTagDeco}).str());
            ++motifCount;
        };
        if (plan.motif == Motif::Thorns) {
            // teeth along the ground and the ceiling: half hidden diamonds look like a grinder
            for (float sx = x0; sx < x1; sx += 300.f) {
                for (int edge = 0; edge < 2; ++edge) {
                    if (rng.uniform() * 10.f >= amount) continue;
                    float ey = edge == 0 ? 0.f : 300.f;
                    for (float tx = sx + 15.f; tx < sx + 300.f && tx < x1; tx += 30.f) {
                        addShape(tx, ey, 45.f, rng.range(.55f, 1.f), edge == 0 ? kChDecoA : kChAccent, -1);
                    }
                }
            }
            // blood dripping from the ceiling
            int drips = static_cast<int>(amount * (x1 - x0) / 2200.f);
            for (int i = 0; i < drips; ++i) {
                float dx = rng.range(x0, x1);
                int len = rng.rangeInt(2, 7);
                for (int k = 0; k < len; ++k) {
                    addShape(dx, 288.f - 6.f * static_cast<float>(k), 0.f, .2f, kChDecoB, -1);
                }
                addShape(dx, 285.f - 6.f * static_cast<float>(len), 45.f, .32f, kChDecoB, -1);
            }
        }
        else if (plan.motif == Motif::Waves) {
            // flowing water lines; more amount = more layers
            int layers = plan.motifAmount >= 8 ? 3 : (plan.motifAmount >= 4 ? 2 : 1);
            float const bases[3] = {55.f, 150.f, 235.f};
            int const waveChannels[3] = {kChDecoA, kChAccent, kChDecoB};
            float gap = std::max<float>(18.f, (x1 - x0) * static_cast<float>(layers) / 4000.f);
            for (int l = 0; l < layers; ++l) {
                float wavelength = rng.range(260.f, 420.f);
                float amp = rng.range(14.f, 30.f);
                float phase = rng.range(0.f, 2.f * kPi);
                float freq = 2.f * kPi / wavelength;
                for (float wx = x0; wx < x1; wx += gap) {
                    float wy = bases[l] + amp * std::sin(freq * wx + phase);
                    float slope = amp * freq * std::cos(freq * wx + phase);
                    addShape(wx, wy, -std::atan(slope) * 180.f / kPi, .42f, waveChannels[l], l == 0 ? -3 : -1);
                }
            }
        }
        else if (plan.motif == Motif::Crystals) {
            // crystal clusters growing from the ground and hanging from the ceiling
            float spacing = std::max<float>(170.f, 620.f - 45.f * amount);
            bool top = false;
            for (float cx = x0 + rng.range(30.f, spacing); cx < x1; cx += spacing * rng.range(.7f, 1.3f)) {
                int shards = rng.rangeInt(3, 6);
                for (int s = 0; s < shards; ++s) {
                    float scale = rng.range(.45f, 1.2f) * (s == 0 ? 1.3f : 1.f);
                    float half = 21.f * scale;  // half diagonal of a square turned 45 degrees
                    float py = top ? 300.f - half * .55f : half * .55f;
                    int channel = s == 0 ? kChDecoA : (s % 2 == 1 ? kChDecoB : kChAccent);
                    addShape(cx + rng.range(-34.f, 34.f), py, 45.f + rng.range(-18.f, 18.f), scale, channel, s == 0 ? -3 : -1);
                }
                top = !top;
            }
            // and a few floating in the air
            int floating = static_cast<int>(amount * (x1 - x0) / 3000.f);
            for (int i = 0; i < floating; ++i) {
                addShape(rng.range(x0, x1), rng.range(80.f, 230.f), 45.f + rng.range(-20.f, 20.f),
                    rng.range(.25f, .55f), kChDecoB, -1);
            }
        }
        else if (plan.motif == Motif::Neon) {
            // thin neon light beams, mostly red with some white
            float spacing = std::max<float>(180.f, 900.f - 70.f * amount);
            float const angles[5] = {0.f, 30.f, -30.f, 60.f, -60.f};
            int beam = 0;
            for (float bx = x0 + rng.range(20.f, spacing); bx < x1; bx += spacing * rng.range(.7f, 1.3f)) {
                float angle = angles[rng.rangeInt(0, 4)];
                float length = rng.range(90.f, 240.f);
                float by = rng.range(40.f, 250.f);
                float rad = angle * kPi / 180.f;
                int channel = beam % 3 == 2 ? kChDecoB : kChDecoA;
                int dots = static_cast<int>(length / 5.f);
                for (int d = 0; d <= dots; ++d) {
                    float t = static_cast<float>(d) * 5.f - length / 2.f;
                    addShape(bx + t * std::cos(rad), by + t * std::sin(rad), -angle, .17f, channel, -1);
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
            if (plan.beatPulse >= 8 && beatIndex % 2 == 0) {
                parts.push_back(pulseTrigger(px, 510.f, blockFlash, kChBlockMain, .03f, fadeOut));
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
                    {kChDecoA, rotateHue(c.decoA, hue), false, .9f},
                    {kChLine, rotateHue(c.line, hue), false, 1.f},
                };
            }
            else if (k % 2 == 0) {
                shift = {
                    {kChBG, mixColor(c.bg, rotateHue(c.pulse, 40.f), .5f), false, 1.f},
                    {kChDecoA, rotateHue(c.decoA, 35.f), false, .9f},
                    {kChLine, rotateHue(c.line, 35.f), false, 1.f},
                };
            }
            else {
                shift = {
                    {kChBG, c.bg, false, 1.f},
                    {kChDecoA, c.decoA, false, .9f},
                    {kChLine, c.line, false, 1.f},
                };
            }
            for (size_t j = 0; j < shift.size(); ++j) {
                parts.push_back(colorTrigger(px, 540.f + 30.f * static_cast<float>(j), shift[j], duration));
            }
            ++shiftCount;
        }
    }

    createFromString(joinParts(parts, ";"), true);

    std::vector<std::string> bits;
    if (recolored > 0) bits.push_back("오브젝트 " + std::to_string(recolored) + "개 색 변경");
    if (ringSets > 0) bits.push_back("원 " + std::to_string(ringSets) + "세트");
    if (particleCount > 0) bits.push_back("파티클 " + std::to_string(particleCount) + "개");
    if (motifCount > 0) bits.push_back("스타일 장식 " + std::to_string(motifCount) + "개");
    if (pulseCount > 0) bits.push_back("펄스 " + std::to_string(pulseCount) + "개");
    if (shiftCount > 0) bits.push_back("색 변화 " + std::to_string(shiftCount) + "번");
    std::string text = std::string("완료 (") + (section ? "선택한 구간" : "레벨 전체") + "): " + plan.styleName;
    if (!bits.empty()) text += " - " + joinParts(bits, ", ");
    return text;
}

} // namespace aimd
