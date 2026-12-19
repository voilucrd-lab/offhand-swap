// OffhandSwap - floating "swap hands" button for LeviLauncher (Android).
//
// Shows a horizontal two-way arrow button on the game HUD. Tapping it sends the keyboard key that
// Minecraft binds to "Swap Offhand" (default: F, Android keycode 34), so main hand <-> off hand swap
// is done by the game itself. No game functions are hooked, so it does not depend on the game build.
//
// Menu (LeviLauncher Mod Menu -> "Doi tay Offhand"):
//   * module switch   : off by default (experimental); the button is only visible while it is on
//   * button size     : 0.6 - 2.0
//   * opacity         : 20 - 100 %
//   * key code        : Android key code sent on tap (34 = F)
// Position / size / fade can also be changed in LeviLauncher's HUD editor.

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <string_view>

#include "pl/Mod.hpp"
#include "pl/ModMenu.hpp"

namespace {

constexpr const char *kTag = "OffhandSwap";
constexpr const char *kModuleId = "offhand_swap";
constexpr const char *kButtonId = "offhand_swap_button";
constexpr int kKeyF = 34; // AKEYCODE_F

struct Settings {
    float size = 1.0f; // 0.6 .. 2.0
    int opacity = 85;  // 20 .. 100 (%)
    int keyCode = kKeyF;
};

std::mutex gMutex;
Settings gSettings;
std::filesystem::path gSettingsFile;

void logInfo(const char *message) {
    __android_log_print(ANDROID_LOG_INFO, kTag, "%s", message);
}

float parseFloat(std::string_view text, float fallback) {
    const std::string s(text);
    char *end = nullptr;
    const float v = std::strtof(s.c_str(), &end);
    return (end != s.c_str() && std::isfinite(v)) ? v : fallback;
}

int parseInt(std::string_view text, int fallback) {
    // Sliders may deliver "85" or "85.0".
    const float v = parseFloat(text, static_cast<float>(fallback));
    return static_cast<int>(std::lround(v));
}

void sanitize(Settings &s) {
    s.size = std::clamp(s.size, 0.6f, 2.0f);
    s.opacity = std::clamp(s.opacity, 20, 100);
    s.keyCode = std::clamp(s.keyCode, 1, 300);
}

void loadSettings() {
    std::ifstream in(gSettingsFile);
    if (!in) return;
    Settings s;
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        const std::string_view value = std::string_view(line).substr(eq + 1);
        if (key == "size") s.size = parseFloat(value, s.size);
        else if (key == "opacity") s.opacity = parseInt(value, s.opacity);
        else if (key == "keyCode") s.keyCode = parseInt(value, s.keyCode);
    }
    sanitize(s);
    std::lock_guard lock(gMutex);
    gSettings = s;
}

void saveSettings(const Settings &s) {
    if (gSettingsFile.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories(gSettingsFile.parent_path(), ec);
    std::ofstream out(gSettingsFile, std::ios::trunc);
    if (!out) return;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f", static_cast<double>(s.size));
    out << "size=" << buf << "\n"
        << "opacity=" << s.opacity << "\n"
        << "keyCode=" << s.keyCode << "\n";
}

// Two horizontal arrows pointing in opposite directions (swap icon).
std::string makeIcon(int opacityPercent) {
    char op[16];
    std::snprintf(op, sizeof(op), "%d.%02d", opacityPercent / 100, opacityPercent % 100);
    std::string svg =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"96\" height=\"48\" viewBox=\"0 0 48 24\">"
        "<g fill=\"none\" stroke=\"#FFFFFF\" stroke-width=\"2.5\" stroke-linecap=\"round\" "
        "stroke-linejoin=\"round\" opacity=\"";
    svg += op;
    svg += "\"><path d=\"M6 7H41M35 2L41 7L35 12\"/><path d=\"M42 17H7M13 12L7 17L13 22\"/></g></svg>";
    return svg;
}

void registerOffhandButton(const Settings &s) {
    using namespace pl::modmenu;
    const float width = std::clamp(1.8f * s.size, 0.6f, 4.0f);
    const float height = std::clamp(1.0f * s.size, 0.6f, 2.0f);
    const std::uint32_t alpha = static_cast<std::uint32_t>(std::clamp(s.opacity, 20, 100) * 255 / 100);

    const bool ok = ButtonBuilder(kButtonId, "Doi tay (Offhand)")
                        .moduleId(kModuleId)
                        .label("<->")
                        .androidKeyCode(s.keyCode)
                        .behavior(ButtonBehavior::Click)
                        .defaultVisible(true)
                        .stylePreset(ButtonStylePreset::Keycap)
                        .styleColors((alpha << 24) | 0x1E1E1Eu, (alpha << 24) | 0x3A7BD5u,
                                     (alpha << 24) | 0xFFFFFFu)
                        .textColor(0xFFFFFFFFu)
                        .sizeScale(width, height)
                        .svgIcon(makeIcon(s.opacity))
                        .onEvent([](std::string_view, ButtonEvent event, float) {
                            if (event == ButtonEvent::Click) logInfo("swap button tapped");
                        })
                        .registerButton();
    if (!ok) logInfo("registerButton failed");
}

void onConfigChanged(std::string_view moduleId, std::string_view key, std::string_view value) {
    if (moduleId != kModuleId) return;
    Settings s;
    {
        std::lock_guard lock(gMutex);
        if (key == "size") gSettings.size = parseFloat(value, gSettings.size);
        else if (key == "opacity") gSettings.opacity = parseInt(value, gSettings.opacity);
        else if (key == "keyCode") gSettings.keyCode = parseInt(value, gSettings.keyCode);
        else return;
        sanitize(gSettings);
        s = gSettings;
    }
    saveSettings(s);
    // The button's look and key are fixed at registration, so rebuild it with the new values.
    pl::modmenu::unregisterButton(kButtonId);
    registerOffhandButton(s);
}

bool registerModuleAndButton() {
    using namespace pl::modmenu;
    Settings s;
    {
        std::lock_guard lock(gMutex);
        s = gSettings;
    }
    const bool moduleOk =
        ModuleBuilder(kModuleId, "Doi tay Offhand (thu nghiem)")
            .description("Nut <-> tren man hinh de doi vat pham tay chinh va tay phu. "
                         "Bat cong tac nay de hien nut. Can phim 'Swap Offhand' trong game la F.")
            .defaultEnabled(false)
            .onToggle([](std::string_view, bool enabled) {
                logInfo(enabled ? "offhand swap enabled" : "offhand swap disabled");
            })
            .onConfigChanged(onConfigChanged)
            .config("size", "Kich thuoc nut", ConfigType::SliderFloat, "1.00", "0.6", "2.0")
            .config("opacity", "Do mo (%)", ConfigType::SliderInt, "85", "20", "100")
            .config("keyCode", "Ma phim gui di (34 = F)", ConfigType::SliderInt, "34", "1", "300")
            .registerModule();
    if (!moduleOk) {
        logInfo("registerModule failed");
        return false;
    }
    registerOffhandButton(s);
    return true;
}

class OffhandSwapMod {
public:
    bool load(pl::mod::ModContext &context) {
        gSettingsFile = context.configDir() / "settings.cfg";
        loadSettings();
        logInfo("loaded");
        return true;
    }

    bool enable(pl::mod::ModContext &) { return registerModuleAndButton(); }

    bool disable(pl::mod::ModContext &) {
        pl::modmenu::unregisterButton(kButtonId);
        pl::modmenu::unregisterModule(kModuleId);
        return true;
    }

    bool unload(pl::mod::ModContext &) { return true; }
};

} // namespace

PL_REGISTER_MOD(OffhandSwapMod, OffhandSwapMod{})
