// A/D -> fare hareketi (turnbind). Oyuna müdahale yok, sadece input simülasyonu.
// A/D -> fare (sens) | Mouse1/Mouse2 -> fare (mouse_sens)
// F1 ac | F2 IKISINI de kapat | Mouse3 / E A/D ac-kapat | R M1/2 ac-kapat
// F6/F7 mouse_sens +/-1 | F9 injection | F11 A/D sens yaz | F12 M1/2 sens yaz | F3 cikis
// Ayarlar her degisiklikte aninda ini'ye yazilir (F10 yeniden okuma kaldırıldı).
#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <fstream>
#include <iostream>
#include <mmsystem.h>
#include <string>
#include <thread>

namespace {
constexpr auto kTick = std::chrono::milliseconds(2);  // ~500 Hz
constexpr double kDegPerCount = 0.022;  // CS2 m_yaw (sens 1.0 başına)
constexpr double kTicksPerSec = 1000.0 / static_cast<double>(kTick.count());
constexpr double kDegPerSecPerPx = kTicksPerSec * kDegPerCount;  // 1 px/tick = 11 d/s

enum class Inject { SendInputApi, MouseEventApi, SplitSteps };

struct Config {
    bool enabled = false;
    double sens = 17.6;        // A/D için derece/saniye
    double mouseSens = 64.0;   // Mouse1/Mouse2 için derece/saniye
    bool mouseTurn = true;     // Mouse1/Mouse2 dönüşü açık mı
    Inject inject = Inject::SendInputApi;
};

std::function<void()> g_save;
std::string config_path();

std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const auto b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string config_path() {
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string full(path);
    const auto slash = full.find_last_of("\\/");
    return (slash == std::string::npos ? std::string() : full.substr(0, slash + 1)) +
           "a_d_mouse.ini";
}

double parse_double(const std::string& v, double fallback) {
    try { return std::stod(v); } catch (...) { return fallback; }
}

Config load_config() {
    Config cfg;
    std::ifstream file(config_path());
    std::string line;
    while (std::getline(file, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = lower(trim(line.substr(0, eq)));
        std::string val = trim(line.substr(eq + 1));
        const auto comment = val.find_first_of(";#");
        if (comment != std::string::npos) val = trim(val.substr(0, comment));
        const std::string v = lower(val);

        if (key == "enabled") {
            cfg.enabled = (v == "1" || v == "true" || v == "acik" || v == "open");
        } else if (key == "sens") {
            cfg.sens = std::max(0.0, parse_double(val, cfg.sens));
        } else if (key == "mouse_sens") {
            cfg.mouseSens = std::max(0.0, parse_double(val, cfg.mouseSens));
        } else if (key == "mouse_turn") {
            cfg.mouseTurn = (v == "1" || v == "true" || v == "acik" || v == "open");
        } else if (key == "inject") {
            if (v == "sendinput" || v == "send_input") cfg.inject = Inject::SendInputApi;
            else if (v == "mouse_event" || v == "mouseevent") cfg.inject = Inject::MouseEventApi;
            else if (v == "1px" || v == "split") cfg.inject = Inject::SplitSteps;
        }
    }
    return cfg;
}

void save_config(bool enabled, double sens, double mouseSens, bool mouseTurn, Inject inject) {
    std::ofstream file(config_path());
    if (!file) return;
    const char* injectText = inject == Inject::SendInputApi ? "sendinput" :
                             (inject == Inject::MouseEventApi ? "mouse_event" : "1px");
    char sensText[32], mouseSensText[32];
    std::snprintf(sensText, sizeof(sensText), "%.1f", sens);
    std::snprintf(mouseSensText, sizeof(mouseSensText), "%.1f", mouseSens);
    file << "; a_d_mouse ayarlari\n"
         << "; Program kapanirken guncel ayarlar otomatik yazilir.\n"
         << "[ayarlar]\n\n"
         << "enabled=" << (enabled ? 1 : 0) << "\n"
         << "sens=" << sensText << "\n"
         << "mouse_sens=" << mouseSensText << "\n"
         << "mouse_turn=" << (mouseTurn ? 1 : 0) << "\n"
         << "inject=" << injectText << "\n";
}

BOOL WINAPI console_ctrl(DWORD type) {
    if (type == CTRL_CLOSE_EVENT || type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT) {
        if (g_save) g_save();
        timeEndPeriod(1);
        return TRUE;
    }
    return FALSE;
}

void move_mouse(int dx, Inject method) {
    if (method == Inject::MouseEventApi) {
        mouse_event(MOUSEEVENTF_MOVE, static_cast<DWORD>(dx), 0, 0, 0);
        return;
    }
    if (method == Inject::SplitSteps) {
        const int step = dx > 0 ? 1 : -1;
        for (int i = 0; i < (dx > 0 ? dx : -dx); ++i) {
            INPUT input{};
            input.type = INPUT_MOUSE;
            input.mi.dx = step;
            input.mi.dwFlags = MOUSEEVENTF_MOVE;
            SendInput(1, &input, sizeof(input));
        }
        return;
    }
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &input, sizeof(input));
}
}  // namespace

int main() {
    timeBeginPeriod(1);
    std::cout << "F1 ac (kilidi acar) | F2 IKISINI kapat + kilitle | Mouse3 / E A/D | R M1/2\n"
              << "F6/F7 mouse_sens +/-1 | F9 injection\n"
              << "F11 A/D sens yaz | F12 M1/2 sens yaz | F3 cikis\n";

    Config cfg;
    bool enabled = false;
    double sens = 17.6;       // A/D için derece/saniye
    double mouseSens = 64.0;  // Mouse1/Mouse2 için derece/saniye
    bool mouseTurn = true;
    bool locked = false;  // F2 sonrası: sadece F1 açabilir
    Inject inject = Inject::SendInputApi;
    double moveAccum = 0.0;
    double mouseAccum = 0.0;

    auto inject_name = [&]() {
        if (inject == Inject::MouseEventApi) return "MOUSE_EVENT";
        if (inject == Inject::SplitSteps) return "1PX STEPS";
        return "SENDINPUT";
    };
    auto print_status = [&]() {
        char aText[16], mText[16], pxText[16];
        std::snprintf(aText, sizeof(aText), "%.1f", sens);
        std::snprintf(mText, sizeof(mText), "%.1f", mouseSens);
        std::snprintf(pxText, sizeof(pxText), "%.1f", sens / kDegPerSecPerPx);
        const std::string line = "A/D: " + std::string(enabled ? "[ACIK] " : "[KAPALI] ") +
                                 aText + " d/s (" + pxText + " px/tick)" +
                                 " | M1/2: " + std::string(mouseTurn ? "[ACIK] " : "[KAPALI] ") +
                                 mText + " d/s" +
                                 (locked ? " | KILITLI (F1)" : "") +
                                 " | Inj: " + inject_name();
        std::cout << '\r' << line
                  << std::string(line.size() < 84 ? 84 - line.size() : 0, ' ')
                  << std::flush;
    };

    bool f1Down = false, f2Down = false, f3Down = false;
    bool f6Down = false, f7Down = false, f9Down = false;
    bool f11Down = false, f12Down = false, m3Down = false, eDown = false, rDown = false;
    auto pressed = [](int vk, bool& wasDown) {
        const bool now = (GetAsyncKeyState(vk) & 0x8000) != 0;
        const bool edge = now && !wasDown;
        wasDown = now;
        return edge;
    };

    // Her değişiklik anında diske yazılır; böylece canlı değer asla
    // diskteki eski dosya tarafından ezilmez.
    auto persist = [&]() { if (g_save) g_save(); };

    auto stop_all = [&]() {  // F2: iki tarafı da durdurur ve kilitler
        enabled = false;
        mouseTurn = false;
        locked = true;
        moveAccum = 0.0;
        mouseAccum = 0.0;
        print_status();
        persist();
    };
    auto toggle_ad = [&]() {  // Mouse3 / E: sadece A/D tarafı
        enabled = !enabled;
        moveAccum = 0.0;
        print_status();
        persist();
    };

    auto apply_config = [&]() {  // sadece açılışta
        cfg = load_config();
        enabled = cfg.enabled;
        sens = cfg.sens;
        mouseSens = cfg.mouseSens;
        mouseTurn = cfg.mouseTurn;
        inject = cfg.inject;
        locked = false;
        moveAccum = 0.0;
        mouseAccum = 0.0;
        print_status();
    };

    apply_config();
    g_save = [&]() { save_config(enabled, sens, mouseSens, mouseTurn, inject); };
    SetConsoleCtrlHandler(console_ctrl, TRUE);

    while (true) {
        if (pressed(VK_F1, f1Down)) {
            locked = false;
            enabled = true;
            print_status();
            persist();
        }
        if (pressed(VK_F2, f2Down)) stop_all();
        const bool m3Pressed = pressed(VK_MBUTTON, m3Down);
        const bool ePressed = pressed('E', eDown);
        if (!locked && (m3Pressed || ePressed)) toggle_ad();
        if (pressed(VK_F6, f6Down)) {
            mouseSens += 1.0;  // üst sınır yok
            print_status();
            persist();
        }
        if (pressed(VK_F7, f7Down)) {
            mouseSens = std::max(0.0, mouseSens - 1.0);
            print_status();
            persist();
        }
        const bool rPressed = pressed('R', rDown);
        if (!locked && rPressed) {
            mouseTurn = !mouseTurn;
            mouseAccum = 0.0;
            print_status();
            persist();
        }
        if (pressed(VK_F9, f9Down)) {
            if (inject == Inject::SendInputApi) inject = Inject::MouseEventApi;
            else if (inject == Inject::MouseEventApi) inject = Inject::SplitSteps;
            else inject = Inject::SendInputApi;
            print_status();
            persist();
        }
        if (pressed(VK_F11, f11Down)) {
            std::cout << "\nA/D sens (derece/saniye): " << std::flush;
            std::string input;
            std::getline(std::cin, input);
            sens = std::max(0.0, parse_double(input, sens));
            print_status();
            persist();
        }
        if (pressed(VK_F12, f12Down)) {
            std::cout << "\nM1/2 sens (derece/saniye): " << std::flush;
            std::string input;
            std::getline(std::cin, input);
            mouseSens = std::max(0.0, parse_double(input, mouseSens));
            print_status();
            persist();
        }
        if (pressed(VK_F3, f3Down)) {
            persist();
            timeEndPeriod(1);
            std::cout << "\nKapatildi.\n";
            return 0;
        }

        int dx = 0;

        // A/D -> fare: genel ac/kapat (F1/F2/Mouse3/E) ile kontrol edilir.
        if (enabled) {
            const bool userA = (GetAsyncKeyState('A') & 0x8000) != 0;
            const bool userD = (GetAsyncKeyState('D') & 0x8000) != 0;
            if (userA || userD) {
                moveAccum += sens / kDegPerSecPerPx;
                const int whole = static_cast<int>(moveAccum);
                moveAccum -= whole;
                if (userA && !userD) dx -= whole;
                else if (userD && !userA) dx += whole;
            } else {
                moveAccum = 0.0;
            }
        } else {
            moveAccum = 0.0;
        }

        // Mouse1 / Mouse2 -> fare: sadece kendi R anahtarina bakar,
        // A/D kapaliyken de calisir.
        const bool leftDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        const bool rightDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        if (mouseTurn && (leftDown || rightDown)) {
            mouseAccum += mouseSens / kDegPerSecPerPx;
            const int whole = static_cast<int>(mouseAccum);
            mouseAccum -= whole;
            if (leftDown && !rightDown) dx -= whole;
            else if (rightDown && !leftDown) dx += whole;
        } else {
            mouseAccum = 0.0;
        }

        if (dx != 0) move_mouse(dx, inject);

        std::this_thread::sleep_for(kTick);
    }
}
