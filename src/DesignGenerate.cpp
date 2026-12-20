// Builds a playable cube, ship or wave part after the end of the level.
#include "DesignEngine.hpp"
#include "DesignUtil.hpp"
#include "StyleLibrary.hpp"

#include <cmath>

using namespace geode::prelude;

namespace aimd {

namespace {

// Room before the new part. The player goes through a speed portal and a cube portal there
// and falls to the ground, so the part always starts the same way: a cube on the ground at
// the chosen speed, whatever the level did before (flying, high up, fast).
constexpr float kRunUp = 390.f;

char const* modeKorean(GenMode mode) {
    switch (mode) {
        case GenMode::Ship: return "쉽";
        case GenMode::Wave: return "웨이브";
        default: return "큐브";
    }
}

char const* difficultyKorean(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "쉬움";
        case Difficulty::Hard: return "어려움";
        case Difficulty::Extreme: return "극악";
        default: return "보통";
    }
}

} // namespace

std::string DesignSession::generate(Plan const& plan, UndoEntry& undo) {
    calibrate();
    float endX = contentEndX();
    bool empty = endX <= 0.f;
    float base = empty ? 30.f : endX + 75.f;
    // column centers sit at 15 + 30k
    float startX = std::ceil((base + kRunUp) / 30.f) * 30.f + 15.f;
    float runX = startX - kRunUp;

    Rng rng(hashString(levelName() + "|gen|" + std::to_string(static_cast<int>(startX))));
    std::vector<std::string> parts;
    auto put = [&](int id, float x, float y) {
        parts.push_back(ObjStr(id, x, y).groups({kTagGameplay}).str());
    };
    auto block = [&](int col, int row) {
        put(kObjBlock, startX + 30.f * static_cast<float>(col), 15.f + 30.f * static_cast<float>(row));
    };
    auto spike = [&](int col, int row) {
        put(kObjSpike, startX + 30.f * static_cast<float>(col), 15.f + 30.f * static_cast<float>(row));
    };
    // tall stacks, so the player passes through one at any height
    auto speedStack = [&](int id, float x) {
        for (float y = 15.f; y <= 405.f; y += 60.f) put(id, x, y);
    };
    auto modeStack = [&](int id, float x) {
        for (float y = 45.f; y <= 405.f; y += 90.f) put(id, x, y);
    };

    int length = std::clamp(plan.genLength, 20, 300);
    Difficulty difficulty = plan.difficulty;
    bool hard = difficulty == Difficulty::Hard || difficulty == Difficulty::Extreme;
    bool fast = plan.gen == GenMode::Cube ? difficulty == Difficulty::Extreme : hard;

    // speed first, so the fall happens at the new speed; then cube mode and a 360 unit run to land
    speedStack(fast ? kSpeedTwo : kSpeedOne, runX);
    modeStack(kPortalCube, runX + 30.f);
    // the player is on the ground now: one portal at ground height is enough
    if (plan.gen == GenMode::Ship) put(kPortalShip, startX, 45.f);
    else if (plan.gen == GenMode::Wave) put(kPortalWave, startX, 45.f);

    if (plan.gen == GenMode::Wave) {
        // a zigzag corridor that follows the wave's 45 degree path (rows 0-9 = the 300 unit wave area)
        int segMin = 2, segMax = 5, below = 2, above = 1;
        switch (difficulty) {
            case Difficulty::Easy: segMin = 3; segMax = 6; below = 2; above = 2; break;
            case Difficulty::Hard: segMin = 2; segMax = 4; below = 1; above = 1; break;
            case Difficulty::Extreme: segMin = 1; segMax = 3; below = 1; above = 1; break;
            default: break;
        }
        int const lead = 4;
        int row = 3;
        int dir = 1;
        int segLeft = rng.rangeInt(segMin, segMax);
        for (int col = 1; col <= length; ++col) {
            int prevRow = row;
            if (col > lead) {
                if (segLeft <= 0) {
                    dir = -dir;
                    segLeft = rng.rangeInt(segMin, segMax);
                }
                int next = row + dir;
                if (next > 7 || next < 2) {
                    dir = -dir;
                    next = row + dir;
                    segLeft = rng.rangeInt(segMin, segMax);
                }
                row = next;
                --segLeft;
            }
            if (col <= lead) continue;
            int lo = std::min<int>(prevRow, row);
            int hi = std::max<int>(prevRow, row);
            int floorTop = lo - below - 1;
            int ceilBottom = hi + above + 1;
            for (int r = 0; r <= floorTop; ++r) block(col, r);
            for (int r = ceilBottom; r <= 9; ++r) block(col, r);
        }
    }
    else if (plan.gen == GenMode::Ship) {
        // a tunnel whose floor and ceiling move up and down
        int opening = 5, stepMin = 3;
        switch (difficulty) {
            case Difficulty::Easy: opening = 6; stepMin = 4; break;
            case Difficulty::Hard: opening = 4; stepMin = 2; break;
            case Difficulty::Extreme: opening = 3; stepMin = 2; break;
            default: break;
        }
        int const stepMax = stepMin + 3;
        int const lead = 6;
        int const maxFloor = 9 - opening - 1;
        int floorTop = 1;
        int nextStep = lead + rng.rangeInt(stepMin, stepMax);
        for (int col = lead + 1; col <= length; ++col) {
            if (col >= nextStep) {
                int delta = (rng.next() & 1u) ? 1 : -1;
                if (floorTop + delta < -1 || floorTop + delta > maxFloor) delta = -delta;
                floorTop += delta;
                nextStep = col + rng.rangeInt(stepMin, stepMax);
            }
            int ceilBottom = floorTop + opening + 1;
            for (int r = 0; r <= floorTop; ++r) block(col, r);
            for (int r = ceilBottom; r <= 9; ++r) block(col, r);
        }
    }
    else {
        // spikes, platforms and small staircases on the ground
        int maxSpikes = 2, gapMin = 5;
        switch (difficulty) {
            case Difficulty::Easy: maxSpikes = 1; gapMin = 6; break;
            case Difficulty::Hard: maxSpikes = 3; gapMin = 4; break;
            case Difficulty::Extreme: maxSpikes = 3; gapMin = 4; break;
            default: break;
        }
        int const gapMax = gapMin + 3;
        int col = 4;
        while (col < length) {
            int kind = rng.rangeInt(0, 2);
            if (kind == 0) {
                int n = rng.rangeInt(1, maxSpikes);
                for (int k = 0; k < n; ++k) spike(col + k, 0);
                col += n;
            }
            else if (kind == 1) {
                for (int k = 0; k < 3; ++k) block(col + k, 0);
                col += 3;
            }
            else {
                block(col, 0);
                block(col + 1, 0);
                block(col + 2, 0);
                block(col + 2, 1);
                block(col + 3, 0);
                block(col + 3, 1);
                col += 4;
            }
            col += rng.rangeInt(gapMin, gapMax);
        }
    }

    if (plan.gen != GenMode::Cube) {
        // back to cube after the flying part
        modeStack(kPortalCube, startX + 30.f * static_cast<float>(length + 3));
    }

    auto created = createFromString(joinParts(parts, ";"), false);
    for (auto obj : created) undo.created.push_back(geode::Ref<GameObject>(obj));

    return std::string(modeKorean(plan.gen)) + " 구간 " + std::to_string(length) + "칸을 만들었어요 (" +
        difficultyKorean(difficulty) + ", x=" + std::to_string(static_cast<int>(startX)) + "부터)";
}

} // namespace aimd
