#include "DesignEngine.hpp"
#include "DesignUtil.hpp"
#include "PlanJson.hpp"
#include "StyleLibrary.hpp"

#include <cmath>
#include <cstdlib>

using namespace geode::prelude;

namespace aimd {

DesignSession::DesignSession(LevelEditorLayer* editor) : m_editor(editor) {
    loadPlan();
}

// ------------------------------------------------------------------ level access

void DesignSession::calibrate() {
    if (m_calibrated || !m_editor) return;
    m_calibrated = true;
    // Place a temporary block to learn how level-string coordinates map to node positions.
    auto created = m_editor->createObjectsFromString("1,1,2,315,3,315", true, true);
    if (!created) return;
    std::vector<GameObject*> probe;
    for (unsigned int i = 0; i < created->count(); ++i) {
        auto obj = static_cast<GameObject*>(created->objectAtIndex(i));
        if (!obj) continue;
        if (probe.empty()) {
            auto pos = obj->getPosition();
            m_offset = CCPoint(pos.x - 315.f, pos.y - 315.f);
        }
        probe.push_back(obj);
    }
    removeObjects(probe);
    if (std::fabs(m_offset.x) > 1000.f || std::fabs(m_offset.y) > 1000.f) {
        m_offset = CCPoint(0.f, 90.f);
    }
}

CCPoint DesignSession::strPos(GameObject* obj) const {
    auto pos = obj->getPosition();
    return CCPoint(pos.x - m_offset.x, pos.y - m_offset.y);
}

std::vector<GameObject*> DesignSession::allObjects() const {
    std::vector<GameObject*> out;
    if (!m_editor || !m_editor->m_objects) return out;
    auto arr = m_editor->m_objects;
    unsigned int count = arr->count();
    out.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        if (auto obj = static_cast<GameObject*>(arr->objectAtIndex(i))) out.push_back(obj);
    }
    return out;
}

std::unordered_set<GameObject*> DesignSession::levelSet() const {
    auto objects = allObjects();
    return std::unordered_set<GameObject*>(objects.begin(), objects.end());
}

std::vector<GameObject*> DesignSession::collectTagged(int tag) const {
    std::vector<GameObject*> out;
    for (auto obj : allObjects()) {
        if (hasGroup(obj, tag)) out.push_back(obj);
    }
    return out;
}

float DesignSession::contentEndX() const {
    float end = 0.f;
    for (auto obj : allObjects()) {
        if (hasGroup(obj, kTagDeco) || isTriggerObject(obj)) continue;
        float x = strPos(obj).x;
        if (x > end) end = x;
    }
    return end;
}

int DesignSession::startSpeedIndex() const {
    auto settings = m_editor ? m_editor->m_levelSettings : nullptr;
    return settings ? static_cast<int>(settings->m_startSpeed) : 0;
}

SpeedMap DesignSession::speedMap() const {
    std::vector<std::pair<float, float>> portals;
    for (auto obj : allObjects()) {
        float speed = speedFromPortal(obj->m_objectID);
        if (speed > 0.f) portals.emplace_back(strPos(obj).x, speed);
    }
    return SpeedMap(speedFromStartIndex(startSpeedIndex()), std::move(portals));
}

std::string DesignSession::levelName() const {
    if (m_editor && m_editor->m_level) return std::string(m_editor->m_level->m_levelName);
    return "";
}

// Reads one key from the object's level-string form, e.g. the target group (51) of a trigger.
int DesignSession::savedKey(GameObject* obj, int key) const {
    std::string data = obj->getSaveString(m_editor);
    size_t i = 0;
    bool isKey = true;
    int currentKey = 0;
    while (i < data.size()) {
        size_t j = data.find(',', i);
        if (j == std::string::npos) j = data.size();
        std::string token = data.substr(i, j - i);
        if (isKey) currentKey = std::atoi(token.c_str());
        else if (currentKey == key) return std::atoi(token.c_str());
        isKey = !isKey;
        i = j + 1;
    }
    return 0;
}

std::unordered_set<int> DesignSession::usedGroups() const {
    std::unordered_set<int> used;
    for (auto obj : allObjects()) {
        for (int g : groupsOf(obj)) used.insert(g);
        if (obj->m_objectID == kObjRotateTrigger && hasGroup(obj, kTagDeco)) {
            used.insert(savedKey(obj, 51));
            used.insert(savedKey(obj, 71));
        }
    }
    return used;
}

// ------------------------------------------------------------------ editing helpers

std::vector<geode::Ref<GameObject>> DesignSession::takeSelection() {
    std::vector<geode::Ref<GameObject>> out;
    auto ui = m_editor ? m_editor->m_editorUI : nullptr;
    if (!ui) return out;
    if (auto arr = ui->getSelectedObjects()) {
        for (unsigned int i = 0; i < arr->count(); ++i) {
            if (auto obj = static_cast<GameObject*>(arr->objectAtIndex(i))) {
                out.push_back(geode::Ref<GameObject>(obj));
            }
        }
    }
    ui->deselectAll();
    return out;
}

void DesignSession::restoreSelection(std::vector<geode::Ref<GameObject>> const& selection) {
    auto ui = m_editor ? m_editor->m_editorUI : nullptr;
    if (!ui || selection.empty()) return;
    auto present = levelSet();
    auto arr = CCArray::create();
    for (auto const& ref : selection) {
        GameObject* obj = ref.data();
        if (obj && present.count(obj)) arr->addObject(obj);
    }
    if (arr->count() > 0) ui->selectObjects(arr, true);
}

std::string DesignSession::decoString() const {
    std::vector<std::string> parts;
    for (auto obj : collectTagged(kTagDeco)) {
        std::string s = obj->getSaveString(m_editor);
        while (!s.empty() && (s.back() == ';' || s.back() == ' ')) s.pop_back();
        if (!s.empty()) parts.push_back(std::move(s));
    }
    return joinParts(parts, ";");
}

std::vector<GameObject*> DesignSession::createFromString(std::string const& data, bool noTouch) {
    std::vector<GameObject*> out;
    if (data.empty() || !m_editor) return out;
    auto arr = m_editor->createObjectsFromString(data, true, true);
    if (!arr) return out;
    for (unsigned int i = 0; i < arr->count(); ++i) {
        auto obj = static_cast<GameObject*>(arr->objectAtIndex(i));
        if (!obj) continue;
        if (noTouch && !isTriggerObject(obj)) obj->m_isNoTouch = true;
        out.push_back(obj);
    }
    return out;
}

void DesignSession::removeObjects(std::vector<GameObject*> const& objects) {
    if (!m_editor) return;
    for (auto obj : objects) {
        if (obj) m_editor->removeObject(obj, true);
    }
}

Rgb DesignSession::readStartColor(int id, Rgb fallback) const {
    auto settings = m_editor ? m_editor->m_levelSettings : nullptr;
    if (!settings || !settings->m_effectManager) return fallback;
    auto action = settings->m_effectManager->getColorAction(id);
    if (!action) return fallback;
    return fromCC(action->m_color);
}

// Sets a start color in the level settings (saved with the level) and in the editor preview.
void DesignSession::setStartColor(int id, Rgb color, bool blending, float opacity, UndoEntry* undo) {
    if (!m_editor) return;
    auto settings = m_editor->m_levelSettings;
    GJEffectManager* managers[2] = {settings ? settings->m_effectManager : nullptr, m_editor->m_effectManager};
    auto cc = toCC(color);
    for (int i = 0; i < 2; ++i) {
        auto manager = managers[i];
        if (!manager || (i == 1 && manager == managers[0])) continue;
        auto action = manager->getColorAction(id);
        if (!action) continue;
        if (i == 0 && undo) {
            ColorSnap snap;
            snap.id = id;
            snap.color = action->m_color;
            snap.blending = action->m_blending;
            snap.opacity = action->m_fromOpacity;
            snap.playerColor = action->m_playerColor;
            snap.copyID = action->m_copyID;
            snap.copyHSV = action->m_copyHSV;
            snap.copyOpacity = action->m_copyOpacity;
            undo->colors.push_back(snap);
        }
        action->m_color = cc;
        action->m_fromColor = cc;
        action->m_toColor = cc;
        action->m_blending = blending;
        action->m_playerColor = 0;
        action->m_copyID = 0;
        action->m_currentOpacity = opacity;
        action->m_fromOpacity = opacity;
        action->m_toOpacity = opacity;
        manager->updateColorAction(action);
    }
}

void DesignSession::restoreColor(ColorSnap const& snap) {
    if (!m_editor) return;
    auto settings = m_editor->m_levelSettings;
    GJEffectManager* managers[2] = {settings ? settings->m_effectManager : nullptr, m_editor->m_effectManager};
    for (int i = 0; i < 2; ++i) {
        auto manager = managers[i];
        if (!manager || (i == 1 && manager == managers[0])) continue;
        auto action = manager->getColorAction(snap.id);
        if (!action) continue;
        action->m_color = snap.color;
        action->m_fromColor = snap.color;
        action->m_toColor = snap.color;
        action->m_blending = snap.blending;
        action->m_playerColor = snap.playerColor;
        action->m_copyID = snap.copyID;
        action->m_copyHSV = snap.copyHSV;
        action->m_copyOpacity = snap.copyOpacity;
        action->m_currentOpacity = snap.opacity;
        action->m_fromOpacity = snap.opacity;
        action->m_toOpacity = snap.opacity;
        manager->updateColorAction(action);
    }
}

void DesignSession::pushUndo(UndoEntry&& entry) {
    m_undo.push_back(std::move(entry));
    if (m_undo.size() > 20) m_undo.erase(m_undo.begin());
}

// ------------------------------------------------------------------ steps

std::string DesignSession::apply(Plan const& plan) {
    if (!m_editor) return "";
    switch (plan.action) {
        case Action::Chat: return "";
        case Action::Undo: return undoLast();
        case Action::Clear: return clearDeco();
        default: break;
    }
    calibrate();
    auto selection = takeSelection();

    UndoEntry entry;
    entry.hadPlan = m_hasLastPlan;
    entry.previousPlan = m_lastPlan;

    std::vector<std::string> summary;
    bool designed = false;
    if (plan.action == Action::Generate && plan.gen != GenMode::None) {
        summary.push_back(generate(plan, entry));
        if (plan.hasStyle) {
            // restyle the whole level so the new part matches
            summary.push_back(design(plan, entry, {}));
            designed = true;
        }
    }
    else {
        summary.push_back(design(plan, entry, selection));
        designed = true;
    }

    if (designed) {
        m_lastPlan = plan;
        m_lastPlan.action = Action::Design;
        m_lastPlan.gen = GenMode::None;
        m_lastPlan.reply.clear();
        m_hasLastPlan = true;
        savePlan();
    }
    pushUndo(std::move(entry));
    restoreSelection(selection);
    return joinParts(summary, "\n");
}

std::string DesignSession::undoLast() {
    if (m_undo.empty()) return "Nothing to undo.";
    calibrate();
    UndoEntry entry = std::move(m_undo.back());
    m_undo.pop_back();
    if (auto ui = m_editor->m_editorUI) ui->deselectAll();

    // generated gameplay
    auto present = levelSet();
    std::vector<GameObject*> generated;
    for (auto const& ref : entry.created) {
        GameObject* obj = ref.data();
        if (obj && present.count(obj)) generated.push_back(obj);
    }
    removeObjects(generated);

    // decorations
    if (entry.restoreDeco) {
        removeObjects(collectTagged(kTagDeco));
        createFromString(entry.decoBefore, true);
    }

    // object colors and glow
    present = levelSet();
    auto changed = CCArray::create();
    for (auto it = entry.objects.rbegin(); it != entry.objects.rend(); ++it) {
        GameObject* obj = it->object.data();
        if (!obj) continue;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = it->baseColor;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = it->detailColor;
        obj->m_hasNoGlow = it->noGlow;
        if (present.count(obj)) changed->addObject(obj);
    }
    if (changed->count() > 0) m_editor->updateObjectColors(changed);

    // start colors
    for (auto it = entry.colors.rbegin(); it != entry.colors.rend(); ++it) {
        restoreColor(*it);
    }

    m_lastPlan = entry.previousPlan;
    m_hasLastPlan = entry.hadPlan;
    savePlan();
    return "Undid the last change.";
}

std::string DesignSession::clearDeco() {
    calibrate();
    auto deco = collectTagged(kTagDeco);
    if (deco.empty()) return "There is no AI decoration to remove.";
    if (auto ui = m_editor->m_editorUI) ui->deselectAll();
    UndoEntry entry;
    entry.restoreDeco = true;
    entry.decoBefore = decoString();
    entry.hadPlan = m_hasLastPlan;
    entry.previousPlan = m_lastPlan;
    removeObjects(deco);
    pushUndo(std::move(entry));
    return "Removed " + std::to_string(deco.size()) + " AI decoration objects. Colors stay as they are.";
}

// ------------------------------------------------------------------ plans

Plan DesignSession::basePlan() {
    if (m_hasLastPlan) {
        Plan plan = m_lastPlan;
        plan.reply.clear();
        plan.action = Action::Design;
        plan.gen = GenMode::None;
        return plan;
    }
    Plan plan = defaultPlan();
    plan.styleName = "Current";
    auto& c = plan.colors;
    c.bg = readStartColor(kChBG, c.bg);
    c.ground = readStartColor(kChGround, c.ground);
    c.line = readStartColor(kChLine, c.line);
    c.object = readStartColor(kChObject, c.object);
    // style channels that were never set are plain white: derive them from the level colors
    auto readStyle = [&](int id, Rgb fallback) {
        Rgb value = readStartColor(id, Rgb{255, 255, 255});
        bool white = value.r == 255 && value.g == 255 && value.b == 255;
        return white ? fallback : value;
    };
    c.blockMain = readStyle(kChBlockMain, c.object);
    c.blockDetail = readStyle(kChBlockDetail, Rgb{0, 0, 0});
    c.spike = readStyle(kChSpike, c.object);
    c.decoA = readStyle(kChDecoA, mixColor(c.object, c.bg, .35f));
    c.decoB = readStyle(kChDecoB, mixColor(c.line, c.object, .5f));
    c.pulse = mixColor(c.bg, c.object, .3f);
    return plan;
}

std::string DesignSession::levelSummaryJson() {
    calibrate();
    int solids = 0, hazards = 0, decorations = 0, triggers = 0, aiDeco = 0, aiGameplay = 0;
    int lastMode = -1;
    float lastModeX = -1.f;
    for (auto obj : allObjects()) {
        if (hasGroup(obj, kTagDeco)) {
            ++aiDeco;
            continue;
        }
        if (hasGroup(obj, kTagGameplay)) ++aiGameplay;
        if (isTriggerObject(obj)) {
            ++triggers;
            continue;
        }
        int type = static_cast<int>(obj->m_objectType);
        if (type == kTypeSolid || type == kTypeSlope) ++solids;
        else if (type == kTypeHazard || type == kTypeAnimatedHazard) ++hazards;
        else if (type == kTypeDecoration) ++decorations;
        int mode = portalMode(obj->m_objectID);
        if (mode >= 0) {
            float x = strPos(obj).x;
            if (x > lastModeX) {
                lastModeX = x;
                lastMode = mode;
            }
        }
    }
    int selected = 0;
    if (auto ui = m_editor->m_editorUI) {
        if (auto arr = ui->getSelectedObjects()) selected = static_cast<int>(arr->count());
    }
    float endX = contentEndX();
    auto speeds = speedMap();
    auto settings = m_editor->m_levelSettings;
    int startMode = settings ? static_cast<int>(settings->m_startMode) : 0;

    matjson::Value v = matjson::Value::object();
    v["level_name"] = levelName();
    v["solid_blocks"] = solids;
    v["hazards"] = hazards;
    v["decorations"] = decorations;
    v["triggers"] = triggers;
    v["ai_decoration_objects"] = aiDeco;
    v["ai_generated_objects"] = aiGameplay;
    v["selected_objects"] = selected;
    v["length_seconds"] = std::round(speeds.timeAt(endX) * 10.0) / 10.0;
    v["end_x"] = static_cast<int>(endX);
    v["start_speed"] = std::string(speedName(startSpeedIndex()));
    v["start_mode"] = std::string(modeName(startMode));
    v["mode_at_end"] = std::string(modeName(lastMode >= 0 ? lastMode : startMode));
    v["song_bpm_setting"] = settingBpm();
    v["undo_steps"] = static_cast<int>(m_undo.size());
    return v.dump(matjson::NO_INDENTATION);
}

std::string DesignSession::planKey() const {
    return "plan-" + levelName();
}

void DesignSession::loadPlan() {
    auto text = geode::Mod::get()->getSavedValue<std::string>(planKey(), "");
    if (text.empty()) return;
    auto json = matjson::parse(text).unwrapOr(matjson::Value());
    if (!json.isObject()) return;
    m_lastPlan = planFromJson(json, defaultPlan());
    m_lastPlan.action = Action::Design;
    m_lastPlan.gen = GenMode::None;
    m_lastPlan.reply.clear();
    m_hasLastPlan = true;
}

void DesignSession::savePlan() {
    std::string text;
    if (m_hasLastPlan) text = planToJson(m_lastPlan, true).dump(matjson::NO_INDENTATION);
    geode::Mod::get()->setSavedValue<std::string>(planKey(), text);
}

} // namespace aimd
