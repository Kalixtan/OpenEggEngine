#include "gmThread.h"
#include "input_bindings.h"
#include "gmTableObject.h"
#include "gmStringObject.h"
#include "../bindings/vector2d_bindings.h"
#include "../core/engine_context.h"
#include "../core/system_config.h"
#include "../core/localization.h"
#include "../render/renderer.h"
#include <string>
#include <algorithm>
#include <utility>
#include <cctype>
#include <cmath>
#include <limits>
#include <cstdio>

// Frontend-neutral input bindings. Keyboard usage codes and logical pad
// buttons are translated by the active platform frontend.
namespace {

PlatformFrontend& Frontend();

constexpr int kNumberedButtonBase = 1024;
constexpr int kAliasBase = 2048;
struct ControllerAlias {
    const char* name;
    int button;
    int fallback;
};
const ControllerAlias kAliases[] = {
    {"JOYSTICK0_CROSS", PlatformPadButton::A, KeyCode::Z},
    {"JOYSTICK0_CIRCLE", PlatformPadButton::B, KeyCode::V},
    {"JOYSTICK0_SQUARE", PlatformPadButton::X, KeyCode::X},
    {"JOYSTICK0_TRIANGLE", PlatformPadButton::Y, KeyCode::C},
    {"JOYSTICK0_ACCEPT", PlatformPadButton::A, KeyCode::Return},
    {"JOYSTICK0_CANCEL", PlatformPadButton::B, KeyCode::Escape},
    {"JOYSTICK0_START", PlatformPadButton::Start, KeyCode::P},
    {"JOYSTICK0_SELECT", PlatformPadButton::Back, KeyCode::Tab},
    {"JOYSTICK0_UP", PlatformPadButton::DpadUp, KeyCode::Up},
    {"JOYSTICK0_DOWN", PlatformPadButton::DpadDown, KeyCode::Down},
    {"JOYSTICK0_LEFT", PlatformPadButton::DpadLeft, KeyCode::Left},
    {"JOYSTICK0_RIGHT", PlatformPadButton::DpadRight, KeyCode::Right},
    {"JOYSTICK0_L1", PlatformPadButton::LeftShoulder, KeyCode::Q},
    {"JOYSTICK0_R1", PlatformPadButton::RightShoulder, KeyCode::E},
    {"JOYSTICK0_L3", PlatformPadButton::LeftStick, KeyCode::N},
    {"JOYSTICK0_R3", PlatformPadButton::RightStick, KeyCode::M},
    {"JOYSTICK0_LS_UP", -1, KeyCode::W},
    {"JOYSTICK0_LS_DOWN", -1, KeyCode::S},
    {"JOYSTICK0_LS_LEFT", -1, KeyCode::A},
    {"JOYSTICK0_LS_RIGHT", -1, KeyCode::D},
    {"JOYSTICK0_L2", -1, KeyCode::Num1},
    {"JOYSTICK0_R2", -1, KeyCode::Num3},
    {"JOYSTICK0_RS_UP", -1, KeyCode::I},
    {"JOYSTICK0_RS_DOWN", -1, KeyCode::K},
    {"JOYSTICK0_RS_LEFT", -1, KeyCode::J},
    {"JOYSTICK0_RS_RIGHT", -1, KeyCode::L},
};
constexpr int kNumberedButtons[] = {
    PlatformPadButton::A, PlatformPadButton::B,
    PlatformPadButton::X, PlatformPadButton::Y,
    PlatformPadButton::LeftShoulder, PlatformPadButton::RightShoulder,
    PlatformPadButton::Back, PlatformPadButton::Start,
    PlatformPadButton::LeftStick, PlatformPadButton::RightStick,
    PlatformPadButton::DpadUp, PlatformPadButton::DpadDown,
    PlatformPadButton::DpadLeft, PlatformPadButton::DpadRight
};
constexpr int kNumberedButtonCount = sizeof(kNumberedButtons) / sizeof(kNumberedButtons[0]);
constexpr int kAliasCount = sizeof(kAliases) / sizeof(kAliases[0]);

int AliasCode(int a_index) {
    const std::string name = kAliases[a_index].name;
    if (name == "JOYSTICK0_ACCEPT") {
        for (int i = 0; i < kAliasCount; ++i)
            if (std::string(kAliases[i].name) == "JOYSTICK0_CROSS") return kAliasBase + i;
    } else if (name == "JOYSTICK0_CANCEL") {
        for (int i = 0; i < kAliasCount; ++i)
            if (std::string(kAliases[i].name) == "JOYSTICK0_CIRCLE") return kAliasBase + i;
    }
    return kAliasBase + a_index;
}

int GM_CDECL gmf_falseBool(gmThread* a_thread) { a_thread->PushInt(0); return GM_OK; }
int GM_CDECL gmf_trueBool(gmThread* a_thread) { a_thread->PushInt(1); return GM_OK; }
int GM_CDECL gmf_zeroFloat(gmThread* a_thread) { a_thread->PushFloat(0.0f); return GM_OK; }
int GM_CDECL gmf_zeroInt(gmThread* a_thread) { a_thread->PushInt(0); return GM_OK; }
int GM_CDECL gmf_emptyString(gmThread* a_thread) { a_thread->PushNewString(""); return GM_OK; }
int GM_CDECL gmf_noop(gmThread* a_thread) { return GM_OK; }

int GM_CDECL gmf_translateString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(text, 0, "");
    Localization* localization = GetEngineContext().localization;
    a_thread->PushNewString(localization ? localization->Translate(text).c_str() : text);
    return GM_OK;
}

struct ImeState {
    std::string text;
    size_t maxCharacters = 64;
    int status = 0;
    bool active = false;
    bool multiline = false;
};
ImeState g_ime;

size_t Utf8Characters(const std::string& a_text) {
    size_t count = 0;
    for (unsigned char byte : a_text)
        if ((byte & 0xc0) != 0x80) ++count;
    return count;
}

std::string StringValue(gmMachine& a_machine, const gmVariable& a_value) {
    if (a_value.m_type != GM_STRING) return {};
    auto* object = static_cast<gmStringObject*>(a_machine.GetObject(a_value.m_value.m_ref));
    return object ? object->GetString() : "";
}

int IntegerValue(const gmVariable& a_value, int a_default) {
    if (a_value.IsFloat()) return static_cast<int>(a_value.GetFloat());
    if (a_value.m_type == GM_INT) return a_value.m_value.m_int;
    return a_default;
}

int GM_CDECL gmf_openIME(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    if (count < 1 || count > 3) return GM_EXCEPTION;

    gmMachine& machine = *a_thread->GetMachine();
    if (g_ime.active) Frontend().StopTextInput();
    std::string initial;
    int maxCharacters = 64;
    bool multiline = false;
    if (count == 1 && a_thread->Param(0).m_type == GM_TABLE) {
        auto* table = static_cast<gmTableObject*>(
            machine.GetObject(a_thread->Param(0).m_value.m_ref));
        if (table) {
            initial = StringValue(machine, table->Get(&machine, "defaultTxt"));
            maxCharacters = IntegerValue(table->Get(&machine, "maxLen"), maxCharacters);
            multiline = IntegerValue(table->Get(&machine, "multiLine"), 0) != 0;
        }
    } else {
        initial = StringValue(machine, a_thread->Param(0));
        if (count == 2)
            maxCharacters = IntegerValue(a_thread->Param(1), maxCharacters);
        else if (count == 3)
            // Retail overload is (defaultText, titleText, maxLength).
            // Desktop has no title UI, but the final argument still limits input.
            maxCharacters = IntegerValue(a_thread->Param(2), maxCharacters);
    }

    g_ime.text = std::move(initial);
    if (maxCharacters <= 0) maxCharacters = 64;
    g_ime.maxCharacters = static_cast<size_t>(std::clamp(maxCharacters, 1, 4096));
    g_ime.multiline = multiline;
    if (!multiline) {
        const size_t newline = g_ime.text.find_first_of("\r\n");
        if (newline != std::string::npos) g_ime.text.resize(newline);
    }
    while (Utf8Characters(g_ime.text) > g_ime.maxCharacters) {
        size_t cut = g_ime.text.size() - 1;
        while (cut > 0 && (static_cast<unsigned char>(g_ime.text[cut]) & 0xc0) == 0x80)
            --cut;
        g_ime.text.resize(cut);
    }
    g_ime.active = true;
    g_ime.status = 1;
    Frontend().StartTextInput();
    a_thread->PushInt(g_ime.status);
    return GM_OK;
}

int GM_CDECL gmf_getIMEStatus(gmThread* a_thread) {
    a_thread->PushInt(g_ime.status);
    return GM_OK;
}

int GM_CDECL gmf_getStringIME(gmThread* a_thread) {
    a_thread->PushNewString(g_ime.text.c_str());
    return GM_OK;
}

// These retail Input methods target the DualShock speaker, which has no
// desktop equivalent. Preserve the argument contracts used by the shipped
// scripts while making the unavailable hardware output a no-op.
int GM_CDECL gmf_loadPadSpeakerSound(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(filename, 0, "");
    (void)filename;
    return GM_OK;
}
int GM_CDECL gmf_playPadSpeakerSound(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(filename, 0, "");
    (void)filename;
    return GM_OK;
}
int GM_CDECL gmf_getPadSpeakerVolume(gmThread* a_thread) {
    a_thread->PushFloat(0.0f);
    return GM_OK;
}
int GM_CDECL gmf_setPadSpeakerVolume(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_FLOAT_OR_INT_PARAM(volume, 0, 0.0f);
    (void)volume;
    return GM_OK;
}

// Virtual key state -- see SetVirtualKeyDown's header comment. File-scope
// (not in the anonymous namespace) so the setters below can reach it.
bool g_virtualKeys[KeyCode::Count] = {false};
bool g_virtualMouseValid = false;
int g_virtualMouseX = 0, g_virtualMouseY = 0;
bool g_virtualMouseButtons[3] = {false, false, false};
bool g_inputEnabled = true;
bool g_disabledUntilAllKeysUp = false;
bool g_doingRealtimeUpdate = false;
float g_typeRate = 38.0f;
float g_typeDelay = 200.0f;
float g_joystickDeadzone = 0.0f;
float g_joystickAsButtonThreshold = 0.0f;
PlatformFrontend* g_frontend = nullptr;

bool AllInputsReleased();

PlatformFrontend& Frontend() { return *g_frontend; }

bool PhysicalAxisAliasDown(const ControllerAlias& alias) {
    if (!g_frontend || !Frontend().IsControllerPresent(0)) return false;
    const std::string name(alias.name);
    if (name == "JOYSTICK0_L2") return Frontend().ControllerTrigger(0, 0) > 0.5f;
    if (name == "JOYSTICK0_R2") return Frontend().ControllerTrigger(0, 1) > 0.5f;
    int axis = -1;
    float sign = 1.0f;
    if (name == "JOYSTICK0_LS_UP") axis = 1;
    else if (name == "JOYSTICK0_LS_DOWN") { axis = 1; sign = -1.0f; }
    else if (name == "JOYSTICK0_LS_LEFT") { axis = 0; sign = -1.0f; }
    else if (name == "JOYSTICK0_LS_RIGHT") axis = 0;
    else if (name == "JOYSTICK0_RS_UP") axis = 3;
    else if (name == "JOYSTICK0_RS_DOWN") { axis = 3; sign = -1.0f; }
    else if (name == "JOYSTICK0_RS_LEFT") { axis = 2; sign = -1.0f; }
    else if (name == "JOYSTICK0_RS_RIGHT") axis = 2;
    if (axis < 0) return false;
    const float threshold = g_joystickAsButtonThreshold > 0.0f ? g_joystickAsButtonThreshold : 0.5f;
    return Frontend().ControllerAxis(0, axis) * sign > threshold;
}

int GM_CDECL gmf_isInputEnabled(gmThread* a_thread) {
    a_thread->PushInt(g_inputEnabled ? 1 : 0);
    return GM_OK;
}

// Retail adds the 0x3f000000 float constant (0.5f) then converts to int;
// on PPC this conversion truncates toward zero. Preserve that behavior.
int GM_CDECL gmf_float2Int(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    // Retail reads the raw value word as a float without checking the GM
    // tag, so use the stack union directly instead of numeric coercion.
    const gmfloat value = a_thread->GetBase()[0].m_value.m_float;
    // Retail executes `fadds value, 0.5f` followed by `fctiwz`. Force the
    // addition to binary32, then model PPC's signed-word conversion results:
    // overflows saturate, while NaN produces the indefinite INT_MIN value.
    volatile float adjusted = value + 0.5f;
    gmint result;
    if (std::isnan(adjusted) || adjusted < -2147483648.0f) {
        result = std::numeric_limits<gmint>::min();
    } else if (adjusted >= 2147483648.0f) {
        result = std::numeric_limits<gmint>::max();
    } else {
        result = static_cast<gmint>(adjusted); // truncation toward zero
    }
    a_thread->PushInt(result);
    return GM_OK;
}
int GM_CDECL gmf_setIsInputEnabled(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(enabled, 0, 0);
    g_inputEnabled = enabled != 0;
    return GM_OK;
}

int GM_CDECL gmf_setTypeRate(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_FLOAT_OR_INT_PARAM(rate, 0, 0.0f);
    g_typeRate = rate;
    return GM_OK;
}
int GM_CDECL gmf_getTypeRate(gmThread* a_thread) {
    a_thread->PushFloat(g_typeRate);
    return GM_OK;
}
int GM_CDECL gmf_setTypeDelay(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_FLOAT_OR_INT_PARAM(delay, 0, 0.0f);
    g_typeDelay = delay;
    return GM_OK;
}
int GM_CDECL gmf_getTypeDelay(gmThread* a_thread) {
    a_thread->PushFloat(g_typeDelay);
    return GM_OK;
}
int GM_CDECL gmf_setJoystickDeadzone(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_FLOAT_OR_INT_PARAM(value, 0, 0.0f);
    g_joystickDeadzone = value;
    return GM_OK;
}
int GM_CDECL gmf_getJoystickDeadzone(gmThread* a_thread) {
    a_thread->PushFloat(g_joystickDeadzone);
    return GM_OK;
}
int GM_CDECL gmf_setJoystickAsButtonThreshold(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_FLOAT_OR_INT_PARAM(value, 0, 0.0f);
    g_joystickAsButtonThreshold = value;
    return GM_OK;
}

int GM_CDECL gmf_setSoftRumble(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    // Retail forwards argument 0 but the concrete PS3 vtable method ignores
    // it and writes argument 1's boolean value to the currently active pad.
    // Preserve the raw GM payload comparison used by the retail wrapper.
    const bool enabled = a_thread->GetBase()[1].m_value.m_int != 0;
    if (g_frontend) Frontend().SetActiveControllerSoftRumble(enabled);
    return GM_OK;
}

int GM_CDECL gmf_getJoystickAsButtonThreshold(gmThread* a_thread) {
    a_thread->PushFloat(g_joystickAsButtonThreshold);
    return GM_OK;
}
int GM_CDECL gmf_disableUntilAllKeysUp(gmThread*) {
    g_disabledUntilAllKeysUp = true;
    return GM_OK;
}
int GM_CDECL gmf_isDisabledUntilAllKeysUp(gmThread* a_thread) {
    // Retail clears this flag in its per-frame Input update once all 155
    // digital input slots are up. This port has no equivalent shared input
    // object update, so refresh the same observable state when queried.
    if (g_disabledUntilAllKeysUp && AllInputsReleased())
        g_disabledUntilAllKeysUp = false;
    a_thread->PushInt(g_disabledUntilAllKeysUp ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_setIsDoingRealtimeUpdate(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(enabled, 0, 0);
    g_doingRealtimeUpdate = enabled != 0;
    return GM_OK;
}
int GM_CDECL gmf_isDoingRealtimeUpdate(gmThread* a_thread) {
    a_thread->PushInt(g_doingRealtimeUpdate ? 1 : 0);
    return GM_OK;
}

bool KeyDown(int code) {
    if (!g_frontend) return false;
    if (code >= 0 && code < 3)
        return g_virtualMouseButtons[code] || Frontend().IsMouseButtonDown(code);
    if (code >= kNumberedButtonBase && code < kNumberedButtonBase + kNumberedButtonCount) {
        const int button = kNumberedButtons[code - kNumberedButtonBase];
        if (Frontend().IsControllerButtonDown(0, button)) return true;
        if (SystemConfig::Get().devKeyboard) return false;
        for (const auto& alias : kAliases) {
            const int key = alias.fallback;
            if (alias.button == button && key > KeyCode::Unknown && key < KeyCode::Count &&
                (g_virtualKeys[key] || Frontend().IsKeyDown(key))) return true;
        }
        return false;
    }
    if (code >= kAliasBase && code < kAliasBase + kAliasCount) {
        const ControllerAlias& alias = kAliases[code - kAliasBase];
        if (alias.button >= 0 && Frontend().IsControllerButtonDown(0, alias.button)) return true;
        if (alias.button < 0 && PhysicalAxisAliasDown(alias)) return true;
        if (SystemConfig::Get().devKeyboard) return false;
        for (int i = 0; i < kAliasCount; ++i) {
            if (AliasCode(i) != code) continue;
            const int key = kAliases[i].fallback;
            if (key > KeyCode::Unknown && key < KeyCode::Count &&
                (g_virtualKeys[key] || Frontend().IsKeyDown(key))) return true;
        }
        return false;
    } else if (!SystemConfig::Get().devKeyboard) {
        return false;
    }
    if (code <= KeyCode::Unknown || code >= KeyCode::Count) return false;
    if (g_virtualKeys[code]) return true;
    return Frontend().IsKeyDown(code);
}

bool AllInputsReleased() {
    for (int code = 0; code < KeyCode::Count; ++code) {
        if (g_virtualKeys[code]) return false;
    }
    if (!g_frontend) return true;
    for (int code = 0; code < KeyCode::Count; ++code) {
        if (KeyDown(code)) return false;
    }
    for (int button = 0; button < 3; ++button) {
        if (g_virtualMouseButtons[button] || Frontend().IsMouseButtonDown(button))
            return false;
    }
    for (int i = 0; i < kNumberedButtonCount; ++i) {
        if (Frontend().IsControllerButtonDown(0, kNumberedButtons[i]))
            return false;
    }
    for (const auto& alias : kAliases)
        if (alias.button < 0 && PhysicalAxisAliasDown(alias)) return false;
    return true;
}

int GM_CDECL gmf_isKeyPressed(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(code, 0, 0);
    a_thread->PushInt(KeyDown(code) ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_isShiftPressed(gmThread* a_thread) {
    a_thread->PushInt((KeyDown(KeyCode::LeftShift) || KeyDown(KeyCode::RightShift)) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_isControlPressed(gmThread* a_thread) {
    a_thread->PushInt((KeyDown(KeyCode::LeftControl) || KeyDown(KeyCode::RightControl)) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_isAltPressed(gmThread* a_thread) {
    a_thread->PushInt((KeyDown(KeyCode::LeftAlt) || KeyDown(KeyCode::RightAlt)) ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_getJoystickAxis(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_INT_PARAM(joyIndex, 0, 0);
    GM_INT_PARAM(axis, 1, 0);
    float value = 0.0f;
    if (g_frontend && Frontend().IsControllerPresent(joyIndex)) {
        value = Frontend().ControllerAxis(joyIndex, axis);
    }
    if (joyIndex == 0 && !SystemConfig::Get().devKeyboard && g_frontend) {
        const auto held = [](int key) {
            return g_virtualKeys[key] || Frontend().IsKeyDown(key);
        };
        float simulated = 0.0f;
        if (axis == 0) {
            if (held(KeyCode::D) || held(KeyCode::Right)) simulated += 1.0f;
            if (held(KeyCode::A) || held(KeyCode::Left)) simulated -= 1.0f;
        } else if (axis == 1) {
            if (held(KeyCode::W) || held(KeyCode::Up)) simulated += 1.0f;
            if (held(KeyCode::S) || held(KeyCode::Down)) simulated -= 1.0f;
        } else if (axis == 2) {
            if (held(KeyCode::L)) simulated += 1.0f;
            if (held(KeyCode::J)) simulated -= 1.0f;
        } else if (axis == 3) {
            if (held(KeyCode::I)) simulated += 1.0f;
            if (held(KeyCode::K)) simulated -= 1.0f;
        }
        if (simulated != 0.0f) value = simulated;
    }
    a_thread->PushFloat(value);
    return GM_OK;
}

int GM_CDECL gmf_isControllerPresent(gmThread* a_thread) {
    // Platformer_PlayMenu treats a false result as a controller-disconnect
    // event and starts the pause process every update. Desktop has a fully
    // supported keyboard input path (including stick emulation), so it is a
    // usable local gameplay device even when no game controller is attached.
    // Reporting that availability here avoids applying the handheld/console
    // disconnect policy to a native PC session.
    a_thread->PushInt(1);
    return GM_OK;

}

void NormalizedMousePos(float& a_x, float& a_y) {
    int x = 0, y = 0;
    if (g_frontend) Frontend().MousePosition(x, y);
    if (g_virtualMouseValid) { x = g_virtualMouseX; y = g_virtualMouseY; }
    Renderer* r = GetEngineContext().renderer;
    int w = r ? r->GetWidth() : 0;
    int h = r ? r->GetHeight() : 0;
    a_x = (w > 0) ? (float)x / (float)w : 0.0f;
    a_y = (h > 0) ? (float)y / (float)h : 0.0f;
}
int GM_CDECL gmf_getMousePosX(gmThread* a_thread) {
    float x, y; NormalizedMousePos(x, y);
    a_thread->PushFloat(x);
    return GM_OK;
}
int GM_CDECL gmf_getMousePosY(gmThread* a_thread) {
    float x, y; NormalizedMousePos(x, y);
    a_thread->PushFloat(y);
    return GM_OK;
}
int GM_CDECL gmf_getMousePosVec(gmThread* a_thread) {
    float x, y; NormalizedMousePos(x, y);
    a_thread->Push(MakeVector2D(*a_thread->GetMachine(), x, y));
    return GM_OK;
}
int GM_CDECL gmf_getMousePos(gmThread* a_thread) { return gmf_getMousePosVec(a_thread); }

int GM_CDECL gmf_setMousePos(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    auto number = [](const gmVariable& value) {
        return value.m_type == GM_FLOAT ? value.m_value.m_float
                                        : static_cast<float>(value.m_value.m_int);
    };
    const float x = number(a_thread->Param(0));
    const float y = number(a_thread->Param(1));
    Renderer* renderer = GetEngineContext().renderer;
    if (!renderer || !g_frontend || !std::isfinite(x) || !std::isfinite(y)) return GM_OK;
    const int width = renderer->GetWidth(), height = renderer->GetHeight();
    if (width <= 0 || height <= 0) return GM_OK;
    const int px = static_cast<int>(std::clamp(x, 0.0f, 1.0f) * (width - 1));
    const int py = static_cast<int>(std::clamp(y, 0.0f, 1.0f) * (height - 1));
    Frontend().SetMousePosition(px, py);
    if (g_virtualMouseValid) { g_virtualMouseX = px; g_virtualMouseY = py; }
    return GM_OK;
}

int GM_CDECL gmf_setLightBar(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(4);
    std::fprintf(stderr, "TODO: Input.setLightBar controller=%d rgb=(%u,%u,%u)\n",
        a_thread->Param(0).m_value.m_int,
        static_cast<unsigned>(a_thread->Param(1).m_value.m_int) & 0xffu,
        static_cast<unsigned>(a_thread->Param(2).m_value.m_int) & 0xffu,
        static_cast<unsigned>(a_thread->Param(3).m_value.m_int) & 0xffu);
    return GM_OK;
}

int GM_CDECL gmf_KEYCODE_GetAscii(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(code, 0, 0);
    bool shift = false;
    if (a_thread->GetNumParams() > 1) { GM_INT_PARAM(s, 1, 0); shift = (s != 0); }

    char c = 0;
    if (code >= KeyCode::A && code <= KeyCode::Z) {
        c = (char)('a' + (code - KeyCode::A));
        if (shift) c = (char)std::toupper((unsigned char)c);
    } else if (code >= KeyCode::Num1 && code <= KeyCode::Num9) {
        static const char kShifted[] = "!@#$%^&*(";
        c = shift ? kShifted[code - KeyCode::Num1] : (char)('1' + (code - KeyCode::Num1));
    } else if (code == KeyCode::Num0) {
        c = shift ? ')' : '0';
    } else if (code == KeyCode::Space) {
        c = ' ';
    } else {
        switch (code) {
            case KeyCode::Minus: c = shift ? '_' : '-'; break;
            case KeyCode::Equals: c = shift ? '+' : '='; break;
            case KeyCode::Comma: c = shift ? '<' : ','; break;
            case KeyCode::Period: c = shift ? '>' : '.'; break;
            case KeyCode::Slash: c = shift ? '?' : '/'; break;
            case KeyCode::Backslash: c = shift ? '|' : '\\'; break;
            case KeyCode::Semicolon: c = shift ? ':' : ';'; break;
            case KeyCode::Apostrophe: c = shift ? '"' : '\''; break;
            case KeyCode::LeftBracket: c = shift ? '{' : '['; break;
            case KeyCode::RightBracket: c = shift ? '}' : ']'; break;
            case KeyCode::Grave: c = shift ? '~' : '`'; break;
            case KeyCode::Keypad0: c = '0'; break;
            case KeyCode::Keypad1: c = '1'; break;
            case KeyCode::Keypad2: c = '2'; break;
            case KeyCode::Keypad3: c = '3'; break;
            case KeyCode::Keypad4: c = '4'; break;
            case KeyCode::Keypad5: c = '5'; break;
            case KeyCode::Keypad6: c = '6'; break;
            case KeyCode::Keypad7: c = '7'; break;
            case KeyCode::Keypad8: c = '8'; break;
            case KeyCode::Keypad9: c = '9'; break;
            case KeyCode::KeypadPlus: c = '+'; break;
            case KeyCode::KeypadMinus: c = '-'; break;
            case KeyCode::KeypadMultiply: c = '*'; break;
            default: c = 0; break;
        }
    }
    if (c == 0) { a_thread->PushNull(); return GM_OK; }
    char buf[2] = { c, 0 };
    a_thread->PushNewString(buf);
    return GM_OK;
}

gmVariable ZeroVec2(gmMachine& a_machine) { return MakeVector2D(a_machine, 0.0f, 0.0f); }
int GM_CDECL gmf_zeroVec2(gmThread* a_thread) {
    a_thread->Push(ZeroVec2(*a_thread->GetMachine()));
    return GM_OK;
}

gmFunctionEntry s_inputLib[] = {
    {"isInputEnabled", gmf_isInputEnabled, nullptr},
    {"setIsInputEnabled", gmf_setIsInputEnabled, nullptr},
    {"float2Int", gmf_float2Int, nullptr},
    {"setTypeRate", gmf_setTypeRate, nullptr},
    {"getTypeRate", gmf_getTypeRate, nullptr},
    {"setTypeDelay", gmf_setTypeDelay, nullptr},
    {"getTypeDelay", gmf_getTypeDelay, nullptr},
    {"setJoystickDeadzone", gmf_setJoystickDeadzone, nullptr},
    {"getJoystickDeadzone", gmf_getJoystickDeadzone, nullptr},
    {"setJoystickAsButtonThreshold", gmf_setJoystickAsButtonThreshold, nullptr},
    {"getJoystickAsButtonThreshold", gmf_getJoystickAsButtonThreshold, nullptr},
    {"disableUntilAllKeysUp", gmf_disableUntilAllKeysUp, nullptr},
    {"isDisabledUntilAllKeysUp", gmf_isDisabledUntilAllKeysUp, nullptr},
    {"setIsDoingRealtimeUpdate", gmf_setIsDoingRealtimeUpdate, nullptr},
    {"isDoingRealtimeUpdate", gmf_isDoingRealtimeUpdate, nullptr},
    {"isKeyPressed", gmf_isKeyPressed, nullptr},
    {"isShiftPressed", gmf_isShiftPressed, nullptr},
    {"isControlPressed", gmf_isControlPressed, nullptr},
    {"isAltPressed", gmf_isAltPressed, nullptr},
    {"getJoystickAxis", gmf_getJoystickAxis, nullptr},
    {"isControllerPresent", gmf_isControllerPresent, nullptr},
    {"getFrontTouchPos", gmf_zeroVec2, nullptr},
    {"getBackTouchPos", gmf_zeroVec2, nullptr},
    // The retail touch wrappers return integer zero for force/duration and a
    // zero Vector2D for the initial position. Desktop has no touch surface.
    {"getTouchForce", gmf_zeroInt, nullptr},
    {"getTouchDuration", gmf_zeroInt, nullptr},
    {"getInitialTouchPos", gmf_zeroVec2, nullptr},
    {"getMousePosVec", gmf_getMousePosVec, nullptr},
    {"getMousePos", gmf_getMousePos, nullptr},
    {"getMousePosX", gmf_getMousePosX, nullptr},
    {"getMousePosY", gmf_getMousePosY, nullptr},
    // The tested PS3 backend leaves the mouse position unchanged.
    {"setMousePos", gmf_setMousePos, nullptr},
    // The tested PS3 call has no observable light-bar effect.
    {"setLightBar", gmf_setLightBar, nullptr},
    {"translateString", gmf_translateString, nullptr},
    {"getFrontTouchCount", gmf_zeroInt, nullptr},
    {"getBackTouchCount", gmf_zeroInt, nullptr},
    {"getWasTouchTap", gmf_falseBool, nullptr},
    {"getIsTouchMoving", gmf_falseBool, nullptr},
    {"getIsTouchHold", gmf_falseBool, nullptr},
    // The selected retail PS3 input vtable's +0x74 target is a bare `blr`.
    // The wrapper booleanizes its unchanged non-null `this` pointer, so the
    // observable result is always true for this concrete retail input type.
    {"getIsShaking", gmf_trueBool, nullptr},
    {"openIME", gmf_openIME, nullptr},
    // Retail getIMEResults is currently a literal integer-zero stub (Input.c
    // 0x74148), not an empty string. Keep the GM value type identical.
    {"getIMEResults", gmf_zeroInt, nullptr},
    {"getIMEStatus", gmf_getIMEStatus, nullptr},
    {"getStringIME", gmf_getStringIME, nullptr},
    {"disableShaking", gmf_noop, nullptr},
    {"enableShaking", gmf_noop, nullptr},
    {"enableBackPanel", gmf_noop, nullptr},
    {"disableBackPanel", gmf_noop, nullptr},
    {"setSoftRumble", gmf_setSoftRumble, nullptr},
    {"loadPadSpeakerSound", gmf_loadPadSpeakerSound, nullptr},
    {"playPadSpeakerSound", gmf_playPadSpeakerSound, nullptr},
    {"getPadSpeakerVolume", gmf_getPadSpeakerVolume, nullptr},
    {"setPadSpeakerVolume", gmf_setPadSpeakerVolume, nullptr},
    {"suppressSharing", gmf_noop, nullptr},
};

} // namespace

void HandleImeText(const std::string& a_text) {
    if (!g_ime.active) return;
    if (g_ime.text.size() + a_text.size() > 16384) return;
    std::string candidate = g_ime.text + a_text;
    if (!g_ime.multiline) {
        const size_t newline = candidate.find_first_of("\r\n");
        if (newline != std::string::npos) candidate.resize(newline);
    }
    if (Utf8Characters(candidate) <= g_ime.maxCharacters)
        g_ime.text = std::move(candidate);
}

bool HandleImeKeyDown(int a_scancode) {
    if (!g_ime.active) return false;
    if (a_scancode == KeyCode::Return) {
        if (g_ime.multiline) {
            if (Utf8Characters(g_ime.text) < g_ime.maxCharacters)
                g_ime.text.push_back('\n');
            return true;
        }
        g_ime.active = false;
        g_ime.status = 4;
        if (g_frontend) Frontend().StopTextInput();
        return true;
    }
    if (a_scancode == KeyCode::Escape) {
        g_ime.active = false;
        // Retail reports state 3 for a canceled OSK and state 4 for confirm;
        // state 5 is reserved for an open/load failure.
        g_ime.status = 3;
        if (g_frontend) Frontend().StopTextInput();
        return true;
    }
    if (a_scancode == KeyCode::Backspace) {
        if (!g_ime.text.empty()) {
            size_t cut = g_ime.text.size() - 1;
            while (cut > 0 && (static_cast<unsigned char>(g_ime.text[cut]) & 0xc0) == 0x80)
                --cut;
            g_ime.text.resize(cut);
        }
        return true;
    }
    return false;
}

void RefreshPlatformControllers() {
    if (g_frontend) Frontend().RefreshControllers();
}

int ControllerEventCodes(int instance, int button, int* codes, int capacity) {
    if (!g_frontend || button < 0) return 0;
    const int controllerIndex = Frontend().ControllerIndexForInstance(instance);
    if (controllerIndex < 0) return 0;
    int count = 0;
    for (int i = 0; i < kNumberedButtonCount; ++i) {
        if (kNumberedButtons[i] == button && count < capacity)
            codes[count++] = kNumberedButtonBase + i;
    }
    for (int i = 0; i < kAliasCount; ++i) {
        if (std::string(kAliases[i].name).find("JOYSTICK0_LS_") == 0) continue;
        if (kAliases[i].button != button) continue;
        const int code = AliasCode(i);
        bool alreadyAdded = false;
        for (int j = 0; j < count; ++j) alreadyAdded |= codes[j] == code;
        if (!alreadyAdded && count < capacity) codes[count++] = code;
    }
    return count;
}

int KeyboardJoystickAliasCodes(int scancode, int* codes, int capacity) {
    int count = 0;
    for (int i = 0; i < kAliasCount; ++i) {
        if (kAliases[i].fallback == scancode && count < capacity) {
            for (int j = 0; j < kNumberedButtonCount && count < capacity; ++j) {
                if (kNumberedButtons[j] != kAliases[i].button) continue;
                const int numbered = kNumberedButtonBase + j;
                bool present = false;
                for (int k = 0; k < count; ++k) present |= codes[k] == numbered;
                if (!present) codes[count++] = numbered;
            }
            if (count >= capacity) break;
            const int code = AliasCode(i);
            bool alreadyAdded = false;
            for (int j = 0; j < count; ++j) alreadyAdded |= codes[j] == code;
            if (!alreadyAdded) codes[count++] = code;
        }
    }
    return count;
}

int HeldControllerCodes(int* codes, int capacity) {
    if (!g_frontend || !Frontend().IsControllerPresent(0)) return 0;
    int count = 0;
    for (int i = 0; i < kNumberedButtonCount; ++i) {
        if (Frontend().IsControllerButtonDown(0, kNumberedButtons[i]) && count < capacity)
            codes[count++] = kNumberedButtonBase + i;
    }
    for (int i = 0; i < kAliasCount; ++i) {
        if (kAliases[i].button < 0 ? !PhysicalAxisAliasDown(kAliases[i]) :
            !Frontend().IsControllerButtonDown(0, kAliases[i].button)) continue;
        const int code = AliasCode(i);
        bool alreadyAdded = false;
        for (int j = 0; j < count; ++j) alreadyAdded |= codes[j] == code;
        if (!alreadyAdded && count < capacity) codes[count++] = code;
    }
    return count;
}

int ControllerAxisButtonCodes(int* codes, int capacity) {
    int count = 0;
    for (int i = 0; i < kAliasCount && count < capacity; ++i)
        if (kAliases[i].button < 0 && PhysicalAxisAliasDown(kAliases[i])) codes[count++] = AliasCode(i);
    return count;
}

void RegisterInputBindings(gmMachine& a_machine, PlatformFrontend& a_frontend) {
    g_typeRate = 38.0f;
    g_typeDelay = 200.0f;
    g_frontend = &a_frontend;
    a_machine.RegisterLibrary(s_inputLib, sizeof(s_inputLib) / sizeof(s_inputLib[0]), "Input");

    a_machine.RegisterLibraryFunction("KEYCODE_GetAscii", gmf_KEYCODE_GetAscii);

    // Retail's exact integer values are not yet recovered. Keep keyboard
    // and controller codes in distinct ranges so their actions stay distinct.
    gmTableObject* g = a_machine.GetGlobals();
    for (int i = 0; i < kNumberedButtonCount; ++i)
        g->Set(&a_machine, ("JOYSTICK0_BUTTON" + std::to_string(i)).c_str(), gmVariable((gmint)(kNumberedButtonBase + i)));
    int crossCode = kAliasBase;
    int circleCode = kAliasBase + 1;
    for (int i = 0; i < kAliasCount; ++i) {
        if (std::string(kAliases[i].name) == "JOYSTICK0_CROSS") crossCode = kAliasBase + i;
        if (std::string(kAliases[i].name) == "JOYSTICK0_CIRCLE") circleCode = kAliasBase + i;
    }
    for (int i = 0; i < kAliasCount; ++i) {
        int code = AliasCode(i);
        // Retail menus use CROSS/ACCEPT and CIRCLE/CANCEL as platform
        // synonyms. They must be one logical key event for one physical
        // button; otherwise a handler that accepts either spelling runs
        // twice when desktop input emits both aliases.
        if (std::string(kAliases[i].name) == "JOYSTICK0_ACCEPT") code = crossCode;
        if (std::string(kAliases[i].name) == "JOYSTICK0_CANCEL") code = circleCode;
        g->Set(&a_machine, kAliases[i].name, gmVariable((gmint)code));
    }

    // Physical trigger and right-stick digital thresholds are not yet mapped.

    g->Set(&a_machine, "MOUSE_LEFTBUTTON", gmVariable((gmint)0));
    g->Set(&a_machine, "MOUSE_RIGHTBUTTON", gmVariable((gmint)1));
    g->Set(&a_machine, "MOUSE_MIDDLEBUTTON", gmVariable((gmint)2));

    // KEYBOARD_* -- stable USB HID keyboard-page usage values.
    struct { const char* name; int code; } kKeys[] = {
        {"KEYBOARD_A", KeyCode::A}, {"KEYBOARD_B", KeyCode::B}, {"KEYBOARD_C", KeyCode::C},
        {"KEYBOARD_D", KeyCode::D}, {"KEYBOARD_E", KeyCode::E}, {"KEYBOARD_F", KeyCode::F},
        {"KEYBOARD_G", KeyCode::G}, {"KEYBOARD_H", KeyCode::H}, {"KEYBOARD_I", KeyCode::I},
        {"KEYBOARD_J", KeyCode::J}, {"KEYBOARD_K", KeyCode::K}, {"KEYBOARD_L", KeyCode::L},
        {"KEYBOARD_M", KeyCode::M}, {"KEYBOARD_N", KeyCode::N}, {"KEYBOARD_O", KeyCode::O},
        {"KEYBOARD_P", KeyCode::P}, {"KEYBOARD_Q", KeyCode::Q}, {"KEYBOARD_R", KeyCode::R},
        {"KEYBOARD_S", KeyCode::S}, {"KEYBOARD_T", KeyCode::T}, {"KEYBOARD_U", KeyCode::U},
        {"KEYBOARD_V", KeyCode::V}, {"KEYBOARD_W", KeyCode::W}, {"KEYBOARD_X", KeyCode::X},
        {"KEYBOARD_Y", KeyCode::Y}, {"KEYBOARD_Z", KeyCode::Z},
        {"KEYBOARD_0", KeyCode::Num0}, {"KEYBOARD_1", KeyCode::Num1}, {"KEYBOARD_2", KeyCode::Num2},
        {"KEYBOARD_3", KeyCode::Num3}, {"KEYBOARD_4", KeyCode::Num4}, {"KEYBOARD_5", KeyCode::Num5},
        {"KEYBOARD_6", KeyCode::Num6}, {"KEYBOARD_7", KeyCode::Num7}, {"KEYBOARD_8", KeyCode::Num8},
        {"KEYBOARD_9", KeyCode::Num9},
        {"KEYBOARD_UP", KeyCode::Up}, {"KEYBOARD_DOWN", KeyCode::Down},
        {"KEYBOARD_LEFT", KeyCode::Left}, {"KEYBOARD_RIGHT", KeyCode::Right},
        {"KEYBOARD_ENTER", KeyCode::Return}, {"KEYBOARD_ESCAPE", KeyCode::Escape},
        {"KEYBOARD_BACKSPACE", KeyCode::Backspace}, {"KEYBOARD_DELETE", KeyCode::Delete},
        {"KEYBOARD_TAB", KeyCode::Tab}, {"KEYBOARD_SPACE", KeyCode::Space},
        {"KEYBOARD_HOME", KeyCode::Home}, {"KEYBOARD_END", KeyCode::End},
        {"KEYBOARD_INSERT", KeyCode::Insert},
        {"KEYBOARD_PAGEUP", KeyCode::PageUp}, {"KEYBOARD_PAGEDOWN", KeyCode::PageDown},
        {"KEYBOARD_LEFTSHIFT", KeyCode::LeftShift}, {"KEYBOARD_RIGHTSHIFT", KeyCode::RightShift},
        {"KEYBOARD_LEFTCONTROL", KeyCode::LeftControl}, {"KEYBOARD_RIGHTCONTROL", KeyCode::RightControl},
        {"KEYBOARD_LEFTALT", KeyCode::LeftAlt},
        {"KEYBOARD_MINUS", KeyCode::Minus}, {"KEYBOARD_PLUS", KeyCode::Equals},
        {"KEYBOARD_COMMA", KeyCode::Comma}, {"KEYBOARD_PERIOD", KeyCode::Period},
        {"KEYBOARD_SLASH", KeyCode::Slash}, {"KEYBOARD_BACKSLASH", KeyCode::Backslash},
        {"KEYBOARD_LEFTSQUAREBRACKET", KeyCode::LeftBracket},
        {"KEYBOARD_RIGHTSQUAREBRACKET", KeyCode::RightBracket},
        {"KEYBOARD_F1", KeyCode::F1}, {"KEYBOARD_F2", KeyCode::F2}, {"KEYBOARD_F3", KeyCode::F3},
        {"KEYBOARD_F4", KeyCode::F4}, {"KEYBOARD_F5", KeyCode::F5}, {"KEYBOARD_F6", KeyCode::F6},
        {"KEYBOARD_F7", KeyCode::F7}, {"KEYBOARD_F8", KeyCode::F8}, {"KEYBOARD_F9", KeyCode::F9},
        {"KEYBOARD_F10", KeyCode::F10}, {"KEYBOARD_F11", KeyCode::F11}, {"KEYBOARD_F12", KeyCode::F12},
        {"KEYBOARD_KEYPAD_1", KeyCode::Keypad1}, {"KEYBOARD_KEYPAD_2", KeyCode::Keypad2},
        {"KEYBOARD_KEYPAD_3", KeyCode::Keypad3}, {"KEYBOARD_KEYPAD_4", KeyCode::Keypad4},
        {"KEYBOARD_KEYPAD_5", KeyCode::Keypad5}, {"KEYBOARD_KEYPAD_6", KeyCode::Keypad6},
        {"KEYBOARD_KEYPAD_7", KeyCode::Keypad7}, {"KEYBOARD_KEYPAD_8", KeyCode::Keypad8},
        {"KEYBOARD_KEYPAD_9", KeyCode::Keypad9}, {"KEYBOARD_KEYPAD_0", KeyCode::Keypad0},
        {"KEYBOARD_KEYPAD_PLUS", KeyCode::KeypadPlus}, {"KEYBOARD_KEYPAD_MINUS", KeyCode::KeypadMinus},
        {"KEYBOARD_KEYPAD_ASTERISK", KeyCode::KeypadMultiply},
    };
    for (auto& k : kKeys) { g->Set(&a_machine, k.name, gmVariable((gmint)k.code)); }
}

float GetInputTypeRate() { return g_typeRate; }
float GetInputTypeDelay() { return g_typeDelay; }

void SetVirtualKeyDown(int a_scancode, bool a_down) {
    if (a_scancode <= KeyCode::Unknown || a_scancode >= KeyCode::Count) return;
    g_virtualKeys[a_scancode] = a_down;
}

void ClearVirtualKeys() {
    for (int i = 0; i < KeyCode::Count; ++i) g_virtualKeys[i] = false;
}

void SetVirtualMousePosition(int a_x, int a_y) {
    g_virtualMouseValid = true;
    g_virtualMouseX = a_x;
    g_virtualMouseY = a_y;
}

void SetVirtualMouseButtonDown(int a_buttonCode, bool a_down) {
    if (a_buttonCode >= 0 && a_buttonCode < 3)
        g_virtualMouseButtons[a_buttonCode] = a_down;
}
