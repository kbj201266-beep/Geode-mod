// Claude API client (raw HTTP: there is no official C++ SDK).
#include "AIClient.hpp"
#include "DesignEngine.hpp"
#include "PlanJson.hpp"
#include "StyleLibrary.hpp"
#include "TextUtil.hpp"

using namespace geode::prelude;

namespace aimd {

namespace {

constexpr char const* kApiUrl = "https://api.anthropic.com/v1/messages";
constexpr char const* kApiVersion = "2026-10-21";
constexpr char const* kFallbackBeta = "server-side-fallback-2026-07-01";

constexpr char const* kSchema = R"json({
  "type": "object",
  "properties": {
    "reply": {"type": "string"},
    "action": {"type": "string", "enum": ["chat", "design", "generate", "undo", "clear"]},
    "style_name": {"type": "string"},
    "colors": {
      "type": "object",
      "properties": {
        "bg": {"type": "string"},
        "ground": {"type": "string"},
        "line": {"type": "string"},
        "object": {"type": "string"},
        "block_main": {"type": "string"},
        "block_detail": {"type": "string"},
        "spike": {"type": "string"},
        "deco_a": {"type": "string"},
        "deco_b": {"type": "string"},
        "pulse": {"type": "string"}
      },
      "required": ["bg", "ground", "line", "object", "block_main", "block_detail", "spike", "deco_a", "deco_b", "pulse"],
      "additionalProperties": false
    },
    "set_level_colors": {"type": "boolean"},
    "recolor_blocks": {"type": "boolean"},
    "rings": {"type": "integer"},
    "ring_spin": {"type": "integer"},
    "particles": {"type": "integer"},
    "beat_pulse": {"type": "integer"},
    "color_shift": {"type": "integer"},
    "rainbow": {"type": "boolean"},
    "motif": {"type": "string", "enum": ["none", "thorns", "waves", "crystals", "neon"]},
    "motif_amount": {"type": "integer"},
    "glow": {"type": "string", "enum": ["on", "off", "keep"]},
    "bpm": {"type": "integer"},
    "generate": {
      "type": "object",
      "properties": {
        "mode": {"type": "string", "enum": ["none", "cube", "ship", "wave"]},
        "length_blocks": {"type": "integer"},
        "difficulty": {"type": "string", "enum": ["easy", "normal", "hard", "extreme"]}
      },
      "required": ["mode", "length_blocks", "difficulty"],
      "additionalProperties": false
    }
  },
  "required": ["reply", "action", "style_name", "colors", "set_level_colors", "recolor_blocks", "rings",
               "ring_spin", "particles", "beat_pulse", "color_shift", "rainbow", "motif", "motif_amount", "glow", "bpm",
               "generate"],
  "additionalProperties": false
})json";

constexpr char const* kInstructions = R"prompt(You are the design assistant inside "AI Map Designer", a mod for the Geometry Dash level editor.
The user chats with you, usually in Korean, to restyle and decorate the level they are editing, or to add new gameplay.
You answer with one JSON object that follows the given schema. The mod applies it to the level right away.

Fields:
- reply: a short, friendly answer in the user's language (one or two sentences, plain text, no markdown). Say what you changed, or answer the question.
- action:
  "design" = restyle or decorate the level (only the selected part, if the level info says objects are selected).
  "generate" = build a new playable part after the end of the level, then restyle the whole level with the other fields.
  "undo" = revert the last change. "clear" = delete every decoration the mod made.
  "chat" = change nothing: for questions, small talk, or requests that are too unclear. Then ask a short question in reply.
- style_name: a short English name for the look (for example "Nine Circles" or "Ocean Night").
- colors: hex colors "#RRGGBB".
  bg = background, ground = ground, line = ground line, object = default object color,
  block_main = solid blocks (outline / main color), block_detail = block fill and details,
  spike = spikes and other hazards, deco_a = outer rings, deco_b = inner rings and particles,
  pulse = the color the background flashes towards on the beat.
- set_level_colors: true to also apply bg, ground, line and object.
- recolor_blocks: true to move the level's existing blocks, spikes and decorations onto block_main, block_detail, spike and deco_b. Use true for a full restyle.
- rings: 0-10, spinning circles made of small blocks behind the gameplay. ring_spin: 0-10, how fast they spin.
- particles: 0-10, small floating particles in the background.
- beat_pulse: 0-10, flashes synced to the song's beat.
- color_shift: 0-10, how often the colors change during the level.
- rainbow: true makes the colors cycle through the rainbow.
- motif: the style's own decoration besides the circles. "thorns" = grinder teeth on the ground and ceiling and
  dripping blood, "waves" = flowing water lines, "crystals" = crystal clusters on the ground and ceiling,
  "neon" = thin neon light beams, "none" = nothing. motif_amount: 0-10, how much of it.
- glow: "on", "off" or "keep" (object glow).
- bpm: the song's BPM if the user gives it, otherwise keep the current value (0 means the mod's setting).
- generate: mode "none" unless action is "generate"; mode "cube", "ship" or "wave"; length_blocks 20-300 (80 if not given); difficulty "easy", "normal", "hard" or "extreme".

Rules:
- Start from the current plan in the message. Change only what the user asks for and copy every other field unchanged.
- A level or style name (such as "Tidal Wave" or "nine circles") is a request for that look, not for a wave or ship part.
- "Make it like X" or "X style" means action "design" with set_level_colors and recolor_blocks true.
- For a level in the style notes below, copy its values exactly and keep its style_name: each one is tuned to look like
  that real level. Change them only where the user asks.
- For any other level, make it look as close as possible to that level's real look (palette, mood, typical decoration).
  For any other theme, invent a fitting palette.
- Blocks and spikes must stand out clearly against the background.
- Keep every number inside its range.

Style notes (the six built-in styles, each made to look like the real level):
)prompt";

std::string styleNotes() {
    std::string notes;
    for (auto const& preset : stylePresets()) {
        auto const& p = preset.plan;
        auto const& c = p.colors;
        notes += "- " + preset.name + ": bg " + toHex(c.bg) + ", ground " + toHex(c.ground) + ", line " + toHex(c.line) +
            ", object " + toHex(c.object) + ", block_main " + toHex(c.blockMain) + ", block_detail " +
            toHex(c.blockDetail) + ", spike " + toHex(c.spike) + ", deco_a " + toHex(c.decoA) + ", deco_b " +
            toHex(c.decoB) + ", pulse " + toHex(c.pulse) + "; rings " + std::to_string(p.rings) + ", ring_spin " +
            std::to_string(p.ringSpin) + ", particles " + std::to_string(p.particles) + ", beat_pulse " +
            std::to_string(p.beatPulse) + ", color_shift " + std::to_string(p.colorShift) + ", glow " +
            glowName(p.glow) + (p.rainbow ? ", rainbow" : "") + ", motif " + motifName(p.motif) +
            ", motif_amount " + std::to_string(p.motifAmount) + "\n  Look: " + preset.notes + "\n";
    }
    return notes;
}

std::string const& systemPrompt() {
    static std::string const prompt = std::string(kInstructions) + styleNotes();
    return prompt;
}

matjson::Value const& outputSchema() {
    static matjson::Value const schema = matjson::parse(kSchema).unwrapOr(matjson::Value::object());
    return schema;
}

std::string lowerAscii(std::string text) {
    for (auto& ch : text) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return text;
}

} // namespace

bool aiEnabled() {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("use-ai")) return false;
    return !trimText(mod->getSettingValue<std::string>("api-key")).empty();
}

std::string aiModelName() {
    auto model = Mod::get()->getSettingValue<std::string>("model");
    if (model != "claude-opus-5-5" && model != "claude-sonnet-5-5" && model != "claude-haiku-5-5") {
        model = "claude-opus-5-5";
    }
    return model;
}

geode::utils::web::WebFuture askClaude(std::string const& request, DesignSession& session) {
    auto mod = Mod::get();
    std::string apiKey = trimText(mod->getSettingValue<std::string>("api-key"));
    std::string model = aiModelName();
    std::string effort = mod->getSettingValue<std::string>("effort");
    if (effort != "low" && effort != "medium" && effort != "high") effort = "low";
    bool fast = mod->getSettingValue<bool>("fast-mode") && model == "claude-opus-5-5";
    // Server-side fallback for refusals (Opus 5.5 and Sonnet 5.5; Haiku has none)
    bool fallbacks = model != "claude-haiku-5-5";

    std::string recent;
    for (auto const& line : session.recentRequests) recent += "- " + line + "\n";
    if (recent.empty()) recent = "(none)\n";

    std::string userText =
        "Level: " + session.levelSummaryJson() + "\n" +
        "Current plan: " + planToJson(session.basePlan()).dump(matjson::NO_INDENTATION) + "\n" +
        "Recent requests (oldest first):\n" + recent +
        "New request: " + request;

    matjson::Value cache = matjson::Value::object();
    cache["type"] = std::string("ephemeral");
    matjson::Value systemBlock = matjson::Value::object();
    systemBlock["type"] = std::string("text");
    systemBlock["text"] = systemPrompt();
    systemBlock["cache_control"] = cache;
    matjson::Value system = matjson::Value::array();
    system.push(systemBlock);

    matjson::Value message = matjson::Value::object();
    message["role"] = std::string("user");
    message["content"] = userText;
    matjson::Value messages = matjson::Value::array();
    messages.push(message);

    matjson::Value format = matjson::Value::object();
    format["type"] = std::string("json_schema");
    format["schema"] = outputSchema();
    matjson::Value outputConfig = matjson::Value::object();
    outputConfig["effort"] = effort;
    outputConfig["format"] = format;

    matjson::Value body = matjson::Value::object();
    body["model"] = model;
    body["max_tokens"] = 16000;
    body["system"] = system;
    body["messages"] = messages;
    body["output_config"] = outputConfig;
    if (fast) body["speed"] = std::string("fast");
    if (fallbacks) body["fallbacks"] = std::string("default");

    geode::utils::web::WebRequest req;
    req.header("x-api-key", apiKey);
    req.header("anthropic-version", kApiVersion);
    if (fallbacks) req.header("anthropic-beta", kFallbackBeta);
    req.bodyJSON(body);
    return req.post(kApiUrl);
}

AIResult parseClaudeResponse(geode::utils::web::WebResponse& res, Plan const& base) {
    AIResult out;
    int code = res.code();
    matjson::Value json = res.json().unwrapOr(matjson::Value());

    std::string apiMessage;
    if (json.isObject() && json.contains("error")) {
        matjson::Value const& err = json["error"];
        if (err.isObject() && err.contains("message")) {
            apiMessage = err["message"].asString().unwrapOr(std::string());
        }
    }

    if (code <= 0) {
        out.error = "인터넷 연결을 확인해주세요. (" + std::string(res.errorMessage()) + ")";
        return out;
    }
    if (!res.ok()) {
        if (code == 401) out.error = "API 키가 올바르지 않아요. 모드 설정에서 키를 확인해주세요.";
        else if (code == 403) out.error = "이 API 키로는 이 모델을 쓸 수 없어요.";
        else if (code == 429) out.error = "요청이 너무 많아요. 잠시 후 다시 해주세요.";
        else if (code >= 500) out.error = "Claude 서버가 바빠요. 잠시 후 다시 해주세요.";
        else if (lowerAscii(apiMessage).find("credit") != std::string::npos) {
            out.error = "API 크레딧이 부족해요. Claude Console의 Billing에서 충전해주세요.";
        }
        else {
            out.error = "API 오류 " + std::to_string(code) + (apiMessage.empty() ? std::string() : ": " + apiMessage);
        }
        return out;
    }

    std::string stopReason;
    if (json.isObject() && json.contains("stop_reason")) {
        stopReason = json["stop_reason"].asString().unwrapOr(std::string());
    }
    if (stopReason == "refusal") {
        out.error = "Claude가 이 요청은 처리할 수 없다고 했어요.";
        return out;
    }

    std::string text;
    if (json.isObject() && json.contains("content")) {
        matjson::Value const& content = json["content"];
        if (content.isArray()) {
            for (auto const& block : content) {
                if (!block.isObject() || !block.contains("type") || !block.contains("text")) continue;
                if (block["type"].asString().unwrapOr(std::string()) != "text") continue;
                text += block["text"].asString().unwrapOr(std::string());
            }
        }
    }
    if (text.empty()) {
        out.error = "Claude의 답을 읽지 못했어요.";
        return out;
    }
    auto parsed = matjson::parse(text).unwrapOr(matjson::Value());
    if (!parsed.isObject()) {
        out.error = stopReason == "max_tokens" ? "Claude의 답이 너무 길어서 잘렸어요." : "Claude의 답을 이해하지 못했어요.";
        return out;
    }
    out.plan = planFromJson(parsed, base);
    out.ok = true;
    return out;
}

} // namespace aimd
