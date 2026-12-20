#pragma once

#include <Geode/Geode.hpp>

#include "Plan.hpp"

#include <string>
#include <unordered_set>
#include <vector>

namespace aimd {

class SpeedMap;

struct ChatLine {
    bool fromUser = false;
    std::string text;
};

struct ObjectSnap {
    geode::Ref<GameObject> object;
    int baseColor = 0;
    int detailColor = 0;
    bool noGlow = false;
};

struct ColorSnap {
    int id = 0;
    cocos2d::ccColor3B color = cocos2d::ccc3(255, 255, 255);
    bool blending = false;
    float opacity = 1.f;
    int playerColor = 0;
    int copyID = 0;
    decltype(ColorAction::m_copyHSV) copyHSV{};
    bool copyOpacity = false;
};

// Everything needed to take one designer step back.
struct UndoEntry {
    bool restoreDeco = false;
    std::string decoBefore;                         // level string of the AI decorations before the step
    std::vector<geode::Ref<GameObject>> created;    // generated gameplay objects
    std::vector<ObjectSnap> objects;                // recolored objects
    std::vector<ColorSnap> colors;                  // changed start colors
    bool hadPlan = false;
    Plan previousPlan;
};

// One per editor. Applies plans to the level and remembers how to undo them.
class DesignSession {
public:
    explicit DesignSession(LevelEditorLayer* editor);

    // Runs a plan and returns a short Korean summary of what changed.
    std::string apply(Plan const& plan);

    // The plan new requests start from: the last design, or the level's current colors.
    Plan basePlan();
    bool hasLastPlan() const { return m_hasLastPlan; }
    Plan const& lastPlan() const { return m_lastPlan; }
    size_t undoCount() const { return m_undo.size(); }

    // Facts about the level for the AI prompt (JSON).
    std::string levelSummaryJson();

    std::vector<ChatLine> chat;
    std::vector<std::string> recentRequests;

private:
    LevelEditorLayer* m_editor = nullptr;
    cocos2d::CCPoint m_offset{0.f, 90.f};
    bool m_calibrated = false;
    Plan m_lastPlan;
    bool m_hasLastPlan = false;
    std::vector<UndoEntry> m_undo;

    // level access
    void calibrate();
    cocos2d::CCPoint strPos(GameObject* obj) const;
    std::vector<GameObject*> allObjects() const;
    std::unordered_set<GameObject*> levelSet() const;
    std::vector<GameObject*> collectTagged(int tag) const;
    float contentEndX() const;
    int startSpeedIndex() const;
    SpeedMap speedMap() const;
    std::string levelName() const;
    int savedKey(GameObject* obj, int key) const;
    std::unordered_set<int> usedGroups() const;

    // editing
    std::vector<geode::Ref<GameObject>> takeSelection();
    void restoreSelection(std::vector<geode::Ref<GameObject>> const& selection);
    std::string decoString() const;
    std::vector<GameObject*> createFromString(std::string const& data, bool noTouch);
    void removeObjects(std::vector<GameObject*> const& objects);
    Rgb readStartColor(int id, Rgb fallback) const;
    void setStartColor(int id, Rgb color, bool blending, float opacity, UndoEntry* undo);
    void restoreColor(ColorSnap const& snap);
    void pushUndo(UndoEntry&& entry);

    // steps
    std::string design(Plan const& plan, UndoEntry& undo, std::vector<geode::Ref<GameObject>> const& selection);
    std::string generate(Plan const& plan, UndoEntry& undo);
    std::string undoLast();
    std::string clearDeco();

    // persistence
    std::string planKey() const;
    void loadPlan();
    void savePlan();
};

} // namespace aimd
