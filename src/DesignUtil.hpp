#pragma once

// Small helpers shared by the design engine files.

#include <Geode/Geode.hpp>

#include "Plan.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace aimd {

// Groups that mark what the mod created
constexpr int kTagDeco = 9990;      // decorations and their triggers
constexpr int kTagGameplay = 9991;  // generated gameplay
constexpr int kGroupPoolStart = 9000;
constexpr int kGroupPoolEnd = 9989;

// Level color channels
constexpr int kChBG = 1000;
constexpr int kChGround = 1001;
constexpr int kChLine = 1002;
constexpr int kChObject = 1004;
constexpr int kChGround2 = 1009;
constexpr int kChMG = 1013;
constexpr int kChMG2 = 1014;

// Color channels the designer uses for its style
constexpr int kChBlockMain = 991;
constexpr int kChBlockDetail = 992;
constexpr int kChSpike = 993;
constexpr int kChDecoA = 994;
constexpr int kChDecoB = 995;
constexpr int kChAccent = 996;
constexpr int kChBackShape = 997;  // big faint shapes far behind, for depth

// Object IDs
constexpr int kObjBlock = 1;
constexpr int kObjSquare = 211;  // plain filled square (no outline): every decoration shape is made of these
constexpr int kObjSpike = 8;
constexpr int kObjColorTrigger = 899;
constexpr int kObjPulseTrigger = 1006;
constexpr int kObjRotateTrigger = 1346;
constexpr int kPortalCube = 12;
constexpr int kPortalShip = 13;
constexpr int kPortalBall = 47;
constexpr int kPortalUfo = 111;
constexpr int kPortalWave = 660;
constexpr int kPortalRobot = 745;
constexpr int kPortalSpider = 1331;
constexpr int kSpeedHalf = 200;
constexpr int kSpeedOne = 201;
constexpr int kSpeedTwo = 202;
constexpr int kSpeedThree = 203;
constexpr int kSpeedFour = 1334;

// GameObjectType values
constexpr int kTypeSolid = 0;
constexpr int kTypeHazard = 2;
constexpr int kTypeDecoration = 7;
constexpr int kTypeSlope = 25;
constexpr int kTypeAnimatedHazard = 47;

constexpr float kPi = 3.14159265358979f;
constexpr float kSpeed1x = 311.58f;

inline std::string num(double value) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.3f", value);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s == "-0") s = "0";
    return s;
}

// Builds one object of a level string: "1,<id>,2,<x>,3,<y>,..."
class ObjStr {
public:
    ObjStr(int id, double x, double y) {
        m_str = "1," + std::to_string(id) + ",2," + num(x) + ",3," + num(y);
    }
    ObjStr& set(int key, double value) {
        m_str += "," + std::to_string(key) + "," + num(value);
        return *this;
    }
    ObjStr& setInt(int key, int value) {
        m_str += "," + std::to_string(key) + "," + std::to_string(value);
        return *this;
    }
    ObjStr& color(Rgb c) {
        return setInt(7, c.r).setInt(8, c.g).setInt(9, c.b);
    }
    ObjStr& groups(std::initializer_list<int> ids) {
        std::string list;
        for (int id : ids) {
            if (id <= 0) continue;
            if (!list.empty()) list += ".";
            list += std::to_string(id);
        }
        if (!list.empty()) m_str += ",57," + list;
        return *this;
    }
    // don't fade, don't enter, no glow
    ObjStr& decoFlags() {
        return setInt(64, 1).setInt(67, 1).setInt(96, 1);
    }
    // don't fade, don't enter, but keep the glow (for shapes that should shine)
    ObjStr& glowFlags() {
        return setInt(64, 1).setInt(67, 1);
    }
    std::string const& str() const {
        return m_str;
    }

private:
    std::string m_str;
};

inline int groupCountOf(GameObject* obj) {
    if (!obj || !obj->m_groups) return 0;
    int count = static_cast<int>(obj->m_groupCount);
    int cap = static_cast<int>(obj->m_groups->size());
    return count < cap ? count : cap;
}

inline bool hasGroup(GameObject* obj, int group) {
    int count = groupCountOf(obj);
    for (int i = 0; i < count; ++i) {
        if (static_cast<int>((*obj->m_groups)[i]) == group) return true;
    }
    return false;
}

inline std::vector<int> groupsOf(GameObject* obj) {
    std::vector<int> out;
    int count = groupCountOf(obj);
    for (int i = 0; i < count; ++i) {
        int g = static_cast<int>((*obj->m_groups)[i]);
        if (g > 0) out.push_back(g);
    }
    return out;
}

inline bool isTriggerObject(GameObject* obj) {
    if (obj->m_isTrigger) return true;
    int id = obj->m_objectID;
    return id == kObjColorTrigger || id == kObjPulseTrigger || id == kObjRotateTrigger;
}

inline float speedFromPortal(int id) {
    switch (id) {
        case kSpeedHalf: return 251.16f;
        case kSpeedOne: return 311.58f;
        case kSpeedTwo: return 387.42f;
        case kSpeedThree: return 468.0f;
        case kSpeedFour: return 576.0f;
        default: return 0.f;
    }
}

// LevelSettingsObject start speed: 0 = 1x, 1 = 0.5x, 2 = 2x, 3 = 3x, 4 = 4x
inline float speedFromStartIndex(int index) {
    switch (index) {
        case 1: return 251.16f;
        case 2: return 387.42f;
        case 3: return 468.0f;
        case 4: return 576.0f;
        default: return 311.58f;
    }
}

inline char const* speedName(int startIndex) {
    switch (startIndex) {
        case 1: return "0.5x";
        case 2: return "2x";
        case 3: return "3x";
        case 4: return "4x";
        default: return "1x";
    }
}

// Gamemode portal -> mode (0 cube, 1 ship, 2 ball, 3 ufo, 4 wave, 5 robot, 6 spider)
inline int portalMode(int id) {
    switch (id) {
        case kPortalCube: return 0;
        case kPortalShip: return 1;
        case kPortalBall: return 2;
        case kPortalUfo: return 3;
        case kPortalWave: return 4;
        case kPortalRobot: return 5;
        case kPortalSpider: return 6;
        default: return -1;
    }
}

inline char const* modeName(int mode) {
    switch (mode) {
        case 1: return "ship";
        case 2: return "ball";
        case 3: return "ufo";
        case 4: return "wave";
        case 5: return "robot";
        case 6: return "spider";
        default: return "cube";
    }
}

// Converts between x position and time, following the speed portals.
class SpeedMap {
public:
    SpeedMap(float startSpeed, std::vector<std::pair<float, float>> portals) {
        std::sort(portals.begin(), portals.end());
        m_segments.push_back(Segment{0.f, startSpeed > 0.f ? startSpeed : kSpeed1x});
        for (auto const& portal : portals) {
            if (portal.second <= 0.f) continue;
            if (portal.first <= 0.f) {
                m_segments.front().speed = portal.second;
                continue;
            }
            m_segments.push_back(Segment{portal.first, portal.second});
        }
    }

    float timeAt(float x) const {
        float t = 0.f;
        for (size_t i = 0; i < m_segments.size(); ++i) {
            float start = m_segments[i].x;
            if (x <= start) break;
            float end = i + 1 < m_segments.size() ? m_segments[i + 1].x : x;
            float stop = end < x ? end : x;
            t += (stop - start) / m_segments[i].speed;
        }
        return t;
    }

    float xAt(float t) const {
        float elapsed = 0.f;
        for (size_t i = 0; i < m_segments.size(); ++i) {
            auto const& seg = m_segments[i];
            if (i + 1 < m_segments.size()) {
                float span = (m_segments[i + 1].x - seg.x) / seg.speed;
                if (t <= elapsed + span) return seg.x + (t - elapsed) * seg.speed;
                elapsed += span;
            }
            else {
                return seg.x + (t - elapsed) * seg.speed;
            }
        }
        return t * kSpeed1x;
    }

private:
    struct Segment {
        float x;
        float speed;
    };
    std::vector<Segment> m_segments;
};

class Rng {
public:
    explicit Rng(uint32_t seed) : m_state(seed ? seed : 0x9E3779B9u) {}

    uint32_t next() {
        uint32_t x = m_state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        m_state = x;
        return x;
    }
    float uniform() {
        return static_cast<float>(next() >> 8) * (1.f / 16777216.f);
    }
    float range(float lo, float hi) {
        return lo + (hi - lo) * uniform();
    }
    int rangeInt(int lo, int hi) {
        if (hi <= lo) return lo;
        return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1));
    }

private:
    uint32_t m_state;
};

inline uint32_t hashString(std::string const& s) {
    uint32_t h = 2166136261u;
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;
    }
    return h;
}

// Hands out free group IDs from 9000-9989.
class GroupAlloc {
public:
    explicit GroupAlloc(std::unordered_set<int> used) : m_used(std::move(used)) {}

    int next() {
        while (m_next <= kGroupPoolEnd && m_used.count(m_next)) ++m_next;
        if (m_next > kGroupPoolEnd) return 0;
        m_used.insert(m_next);
        return m_next++;
    }

private:
    std::unordered_set<int> m_used;
    int m_next = kGroupPoolStart;
};

inline cocos2d::ccColor3B toCC(Rgb c) {
    return cocos2d::ccc3(c.r, c.g, c.b);
}

inline Rgb fromCC(cocos2d::ccColor3B c) {
    return Rgb{c.r, c.g, c.b};
}

inline std::string joinParts(std::vector<std::string> const& parts, char const* separator) {
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += separator;
        out += parts[i];
    }
    return out;
}

inline int settingBpm() {
    auto value = geode::Mod::get()->getSettingValue<int64_t>("bpm");
    if (value < 40 || value > 400) return 140;
    return static_cast<int>(value);
}

inline float settingBeatOffset() {
    auto value = geode::Mod::get()->getSettingValue<double>("beat-offset");
    if (!(value >= 0.0) || value > 60.0) return 0.f;
    return static_cast<float>(value);
}

} // namespace aimd
