#include "kamo_game_menu.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "kamo_frontend.h"
#include "kamo_settings.h"
#include "launcher_theme_overrides.h"
#include "recomp_runtime_ui.h"

namespace kamo {
namespace {

std::filesystem::path g_dir;  // kamo.ini's folder
bool g_spanish = false;

// The footer GBARecomp's menu builds, and the same in plain words.
constexpr const char* kFooter = "Select  Select    Back  Back    D-pad / Arrows  Navigate";

// English text of GBARecomp's menu -> Spanish.
const std::unordered_map<std::string, const char*>& spanish_texts() {
    static const std::unordered_map<std::string, const char*> texts = {
        {"Game settings", "Menú del juego"},
        {"Settings", "Menú"},
        {"Display", "Pantalla"},
        {"Graphics", "Imagen"},
        {"Audio", "Sonido"},
        {"System", "Partida"},
        {"Shortcuts", "Atajos"},
        {"Resume", "Seguir jugando"},
        {"< Back", "< Volver"},
        {"On", "Sí"},
        {"Off", "No"},
        {"Unavailable", "No disponible"},
        {"(not set)", "(vacío)"},
        {"Applied", "Aplicado"},
        {"Done", "Hecho"},
        {"Saved", "Guardado"},
        {"Press again to confirm", "Pulsa otra vez para confirmar"},
        {"Press again to quit", "Pulsa otra vez para salir"},
        {"Press again for the launcher", "Pulsa otra vez para volver al menú"},
        // Display
        {"Fullscreen", "Pantalla completa"},
        {"Choose windowed or fullscreen output.", "En ventana o a pantalla completa."},
        {"Windowed", "En ventana"},
        {"Borderless", "Sin bordes"},
        {"Exclusive", "Exclusiva"},
        {"Window scale", "Tamaño de la ventana"},
        {"Resize the window in native-size steps.", "En pasos del tamaño original."},
        {"Show FPS", "Mostrar FPS"},
        {"Frames shown per second, in a corner of the screen.",
         "Los fotogramas por segundo, en una esquina de la pantalla."},
        {"Stretch to fill the screen (16:9)", "Estirar para llenar la pantalla (16:9)"},
        {"Covers the bars at the sides of a 16:9 screen; the picture looks wider.",
         "Cubre las franjas de los lados en una pantalla 16:9; la imagen se ve más ancha."},
        {"Image filter", "Filtro de imagen"},
        {"HQ2x-HQ4x round off the edges of the pixel art and use more CPU.",
         "HQ2x-HQ4x redondean los bordes del pixel art y usan más CPU."},
        {"Sharp pixels", "Píxeles nítidos"},
        {"Smooth", "Suave"},
        {"Resolution scale", "Escala de resolución"},
        {"View mode", "Vista"},
        {"Native", "Original"},
        // Audio
        {"Enable or mute game audio output.", "Activa o silencia el sonido del juego."},
        {"Volume", "Volumen"},
        {"Set the in-game mixer volume.", "El volumen del juego."},
        {"Enhanced audio", "Sonido mejorado"},
        {"High-precision mix, without the 8-bit hiss.", "Mezcla de alta precisión, sin el siseo de 8 bits."},
        // System
        {"Resume game", "Seguir jugando"},
        {"Close settings and return to the game.", "Cierra el menú y vuelve al juego."},
        {"State slot", "Ranura"},
        {"The slot Save state and Load state use.", "La que usan Guardar y Cargar."},
        {"Save state", "Guardar en la ranura"},
        {"Save the current state.", "Guarda la partida tal como está en la ranura elegida."},
        {"Load state", "Cargar la ranura"},
        {"Load the current state slot.", "Vuelve a la partida guardada en la ranura elegida."},
        {"Slot used by Save state and Load state (slots 1-9 also have function-key shortcuts).",
         "La que usan Guardar y Cargar."},
        {"Save the current position to this slot.", "Guarda la partida tal como está en esta ranura."},
        {"Restore the selected state slot.", "Vuelve a la partida guardada en esta ranura."},
        {"Input", "Controles"},
        {"Pause in menu", "Pausar con el menú abierto"},
        // Online match menu
        {"Online match", "Partida online: el juego sigue en marcha"},
        {"Save and leave", "Guardar y salir"},
        {"Saves the online match and returns to the menu. Press twice.",
         "Guarda la partida online y vuelve al menú. Púlsalo dos veces."},
        {"Press again to save and leave", "Pulsa otra vez para guardar y salir"},
        {"Hold the game while a menu is open.", "El juego se detiene mientras el menú está abierto."},
        {"Reset game", "Reiniciar el juego"},
        {"Reset the emulated machine.", "Vuelve a empezar desde el encendido."},
        {"Back to main menu", "Volver al menú principal"},
        {"Select twice within 3 seconds to leave the game.",
         "Púlsalo dos veces en 3 segundos para salir del juego."},
        // Shortcuts (KAMO's own rows below)
        {"Game menu (alone and online)", "Menú del juego (solo y online)"},
        {"Game menu on a gamepad (click a stick)", "Menú del juego con mando (pulsa un stick)"},
        {"Full screen", "Pantalla completa"},
        {"Quick save to slot 1-9", "Guardado rápido en la ranura 1-9"},
        {"Load slot 2-9", "Cargar la ranura 2-9"},
        {"Pause", "Pausa"},
        {"Fast forward while held", "Acelerar mientras la mantienes"},
        {"Show FPS (and the connection, online)", "Mostrar FPS (y la conexión, online)"},
        // Controls (KAMO's own rows below)
        {"Keyboard", "Teclado"},
        {"Gamepad", "Mando"},
        {"Keyboard key for this GBA button. Changes at once; the arrows move.",
         "Tecla para este botón de la GBA. Cambia al momento; las flechas mueven."},
        {"Gamepad button for this GBA button. Changes at once; the d-pad and the left stick move.",
         "Botón del mando para este botón de la GBA. Cambia al momento; la cruceta y el stick izquierdo mueven."},
        {"Default controls", "Controles por defecto"},
        {"Keyboard and gamepad back to their defaults (A = Z, B = X).",
         "Teclado y mando como venían (A = Z, B = X)."},
        {"Other", "Otra"},
        {"Space", "Espacio"},
        {"Right Shift", "Shift derecho"},
        {"Left Shift", "Shift izquierdo"},
        {"Backspace", "Retroceso"},
        {"Right Ctrl", "Ctrl derecho"},
    };
    return texts;
}

const char* translate(const char* text) {
    if (!text || !text[0]) return nullptr;
    if (std::strcmp(text, "OPEN") == 0) return "";  // action rows show no value
    if (std::strcmp(text, kFooter) == 0)
        return g_spanish ? "Enter / A: elegir    Esc / B: volver    Flechas / cruceta: moverse"
                         : "Enter / A: select    Esc / B: back    Arrows / D-pad: move";
    if (!g_spanish) return nullptr;
    const auto& texts = spanish_texts();
    const auto found = texts.find(text);
    return found == texts.end() ? nullptr : found->second;
}

// Options > Shortcuts, as rows of the in-game menu's Shortcuts page (nothing to change there).
struct Shortcut { const char* key; const char* keys; const char* what; };
const Shortcut kShortcuts[] = {
    {"kamo.shortcut.menu", "F1 / Esc", "Game menu (alone and online)"},
    {"kamo.shortcut.pad", "L3 / R3 / Guide", "Game menu on a gamepad (click a stick)"},
    {"kamo.shortcut.full", "Alt + Enter", "Full screen"},
    {"kamo.shortcut.save", "Shift + F1..F9", "Quick save to slot 1-9"},
    {"kamo.shortcut.load", "F2..F9", "Load slot 2-9"},
    {"kamo.shortcut.pause", "Shift + P", "Pause"},
    {"kamo.shortcut.fast", "Tab", "Fast forward while held"},
    {"kamo.shortcut.fps", "F", "Show FPS (and the connection, online)"},
};

// Controls: the GBA buttons a player may move, on the keyboard (keybinds.ini [player1], SDL key
// names, the same file Options > Controls writes) and on a gamepad (input.ini [mapping], SDL
// gamepad sources). The game re-reads both as soon as a row changes (keys "input.*").
struct ControlButton { const char* id; const char* label; const char* key; const char* pad; };
const ControlButton kControls[] = {
    {"a", "A", "Z", "a"},
    {"b", "B", "X", "b"},
    {"l", "L", "C", "leftshoulder"},
    {"r", "R", "V", "rightshoulder"},
    {"start", "Start", "Return", "start"},
    {"select", "Select", "Right Shift", "back"},
};
constexpr std::size_t kControlCount = std::size(kControls);

// Choices: the keys and gamepad buttons on offer, then "Other" (a key chosen in Options).
const char* const kKeyNames[] = {"Z", "X", "C", "V", "A", "S", "D", "Q", "W", "E",
                                 "Space", "Return", "Right Shift", "Left Shift", "Backspace", "Right Ctrl"};
const char* const kKeyLabels[] = {"Z", "X", "C", "V", "A", "S", "D", "Q", "W", "E",
                                  "Space", "Enter", "Right Shift", "Left Shift", "Backspace", "Right Ctrl", "Other"};
const char* const kPadNames[] = {"a", "b", "x", "y", "leftshoulder", "rightshoulder",
                                 "lefttrigger+", "righttrigger+", "start", "back"};
const char* const kPadLabels[] = {"A / Cross", "B / Circle", "X / Square", "Y / Triangle", "LB / L1", "RB / R1",
                                  "LT / L2", "RT / R2", "Start", "Back / Select", "Other"};
constexpr int kKeyOther = static_cast<int>(std::size(kKeyNames));
constexpr int kPadOther = static_cast<int>(std::size(kPadNames));

constexpr const char* kKeyPrefix = "input.kamo.key.";
constexpr const char* kPadPrefix = "input.kamo.pad.";
constexpr const char* kResetKey = "input.kamo.reset";

std::string g_item_keys[kControlCount * 2];

std::string trim_text(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    const auto e = s.find_last_not_of(" \t\r\n");
    return b == std::string::npos ? std::string{} : s.substr(b, e - b + 1);
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// The control a menu key names: its index, and whether it is the gamepad row.
int control_of(const char* key, bool& pad) {
    if (!key) return -1;
    const char* id = nullptr;
    if (std::strncmp(key, kKeyPrefix, std::strlen(kKeyPrefix)) == 0) { pad = false; id = key + std::strlen(kKeyPrefix); }
    else if (std::strncmp(key, kPadPrefix, std::strlen(kPadPrefix)) == 0) { pad = true; id = key + std::strlen(kPadPrefix); }
    else return -1;
    for (std::size_t i = 0; i < kControlCount; ++i)
        if (std::strcmp(id, kControls[i].id) == 0) return static_cast<int>(i);
    return -1;
}

// input.ini: the gamepad source of control `c`. A [mapping.<guid>] section (one gamepad's own
// binds) wins over [mapping]; set_pad_source writes every one of them.
std::string pad_source(std::size_t c) {
    std::ifstream in(g_dir / "input.ini");
    std::string line, section, global, own;
    while (std::getline(in, line)) {
        line = trim_text(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (line[0] == '[') { section = line; continue; }
        const auto eq = line.find('=');
        if (eq == std::string::npos || trim_text(line.substr(0, eq)) != kControls[c].id) continue;
        const auto value = lower(trim_text(line.substr(eq + 1)));
        if (section == "[mapping]") global = value;
        else if (section.rfind("[mapping.", 0) == 0 && own.empty()) own = value;
    }
    if (!own.empty()) return own;
    return global.empty() ? std::string(kControls[c].pad) : global;
}

void set_pad_source(std::size_t c, const std::string& value) {
    std::vector<std::string> lines;
    {
        std::ifstream in(g_dir / "input.ini");
        std::string line;
        while (std::getline(in, line)) lines.push_back(line);
    }
    const std::string id = kControls[c].id;
    std::string column = id;
    column.resize(std::max<std::size_t>(column.size() + 1, 12), ' ');  // input.ini's key column
    std::string section;
    bool has_mapping = false, in_mapping = false, written_global = false;
    std::size_t mapping_end = lines.size();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto t = trim_text(lines[i]);
        if (!t.empty() && t[0] == '[') {
            if (in_mapping) mapping_end = i;
            section = t;
            in_mapping = t == "[mapping]";
            has_mapping |= in_mapping;
            continue;
        }
        const auto eq = t.find('=');
        if (eq == std::string::npos || trim_text(t.substr(0, eq)) != id) continue;
        if (section == "[mapping]" || section.rfind("[mapping.", 0) == 0) {
            lines[i] = column + "= " + value;
            written_global |= section == "[mapping]";
        }
    }
    if (!written_global) {
        if (!has_mapping) { lines.push_back("[mapping]"); mapping_end = lines.size(); }
        lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(mapping_end), column + "= " + value);
    }
    std::ofstream out(g_dir / "input.ini", std::ios::trunc);
    for (const auto& line : lines) out << line << "\n";
}

int menu_get(const char* key, int* out) {
    bool pad = false;
    const int c = control_of(key, pad);
    if (c < 0 || !out) return 0;
    if (pad) {
        const auto source = pad_source(static_cast<std::size_t>(c));
        *out = kPadOther;
        for (int i = 0; i < kPadOther; ++i)
            if (source == kPadNames[i]) *out = i;
    } else {
        KeyBinding keys[kButtonCount];
        load_keys(g_dir, keys);
        *out = kKeyOther;
        for (const auto& k : keys)
            if (std::strcmp(k.id, kControls[c].id) == 0)
                for (int i = 0; i < kKeyOther; ++i)
                    if (lower(k.key) == lower(kKeyNames[i])) *out = i;
    }
    return 1;
}

int menu_set(const char* key, int value) {
    bool pad = false;
    const int c = control_of(key, pad);
    if (c < 0) return 0;
    if (pad) {
        if (value >= 0 && value < kPadOther) set_pad_source(static_cast<std::size_t>(c), kPadNames[value]);
    } else if (value >= 0 && value < kKeyOther) {
        KeyBinding keys[kButtonCount];
        load_keys(g_dir, keys);
        for (auto& k : keys)
            if (std::strcmp(k.id, kControls[c].id) == 0) k.key = kKeyNames[value];
        save_keys(g_dir, keys);
    }
    return 1;  // "Other" stays as it is: a key chosen in Options > Controls
}

void reset_controls() {
    KeyBinding keys[kButtonCount];
    load_keys(g_dir, keys);
    for (auto& k : keys)
        for (const auto& c : kControls)
            if (std::strcmp(k.id, c.id) == 0) k.key = c.key;
    save_keys(g_dir, keys);
    for (std::size_t c = 0; c < kControlCount; ++c) set_pad_source(c, kControls[c].pad);
}

RecompRuntimeUiItem g_items[std::size(kShortcuts) + kControlCount * 2 + 1];

int menu_action(const char* key) {
    if (key && std::strcmp(key, kResetKey) == 0) { reset_controls(); return 1; }
    return key && std::strncmp(key, "kamo.shortcut.", 14) == 0;  // shortcut rows do nothing
}

// A setting changed in the in-game menu: kamo.ini keeps it for the next game.
void menu_changed(const char* key, int value) {
    if (!key) return;
    Settings s = load_settings(g_dir);
    if (std::strcmp(key, RECOMP_RUNTIME_UI_KEY_FULLSCREEN) == 0) s.fullscreen = value != 0;
    else if (std::strcmp(key, RECOMP_RUNTIME_UI_KEY_WINDOW_SCALE) == 0) s.scale = std::clamp(value, 1, 6);
    else if (std::strcmp(key, RECOMP_RUNTIME_UI_KEY_VOLUME) == 0) s.volume = std::clamp(value, 0, 100);
    else if (std::strcmp(key, "display.stretch") == 0) s.stretch = value != 0;
    else if (std::strcmp(key, "display.image_filter") == 0) {
        static const char* const ids[] = {"nearest", "smooth", "hq2x", "hq3x", "hq4x"};
        s.filter = ids[std::clamp(value, 0, 4)];
    } else {
        return;
    }
    save_settings(g_dir, s);
}

}  // namespace

void setup_game_menu(gbarecomp::RunOptions& options, const std::filesystem::path& dir) {
    g_dir = dir;
    g_spanish = use_spanish();
    recomp_runtime_ui_set_translator(translate);
    // KAMO's menu colours over GBARecomp's GBA theme, and the menu's font.
    launcher_theme_load_game_overrides((dir / "assets" / "kamo" / "menu" / "game-menu-theme.ini").string().c_str());
    static const std::string font = (dir / "assets" / "fonts" / "LatoLatin-Bold.ttf").string();
    gbarecomp::set_runtime_ui_font(font.c_str());

    std::size_t n = 0;
    for (std::size_t i = 0; i < kControlCount * 2; ++i) {
        const bool pad = i >= kControlCount;
        const ControlButton& c = kControls[i % kControlCount];
        g_item_keys[i] = std::string(pad ? kPadPrefix : kKeyPrefix) + c.id;
        RecompRuntimeUiItem& item = g_items[n++];
        item = {};
        item.key = g_item_keys[i].c_str();
        item.section = pad ? "Gamepad" : "Keyboard";
        item.label = c.label;
        item.description = pad ? "Gamepad button for this GBA button. Changes at once; the d-pad and the left stick move."
                               : "Keyboard key for this GBA button. Changes at once; the arrows move.";
        item.type = RECOMP_RUNTIME_UI_CHOICE;
        item.minimum = 0;
        item.maximum = pad ? kPadOther : kKeyOther;
        item.step = 1;
        item.choices = pad ? kPadLabels : kKeyLabels;
        item.choice_count = pad ? std::size(kPadLabels) : std::size(kKeyLabels);
    }
    {
        RecompRuntimeUiItem& item = g_items[n++];
        item = {};
        item.key = kResetKey;
        item.section = "Gamepad";
        item.label = "Default controls";
        item.description = "Keyboard and gamepad back to their defaults (A = Z, B = X).";
        item.type = RECOMP_RUNTIME_UI_ACTION;
    }
    for (std::size_t i = 0; i < std::size(kShortcuts); ++i) {
        RecompRuntimeUiItem& item = g_items[n++];
        item = {};
        item.key = kShortcuts[i].key;
        item.section = "Shortcuts";
        item.label = kShortcuts[i].keys;
        item.description = kShortcuts[i].what;
        item.type = RECOMP_RUNTIME_UI_ACTION;
    }
    options.ui_extra_items = g_items;
    options.ui_extra_item_count = n;
    options.ui_get = menu_get;
    options.ui_set = menu_set;
    options.ui_action = menu_action;
    options.ui_changed = menu_changed;
}

}  // namespace kamo
