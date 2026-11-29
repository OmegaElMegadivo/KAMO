#include "kamo_game_menu.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>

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
        {"Saves the match for every player and returns to the menu. Press twice.",
         "Guarda la partida de todos y vuelve al menú. Púlsalo dos veces."},
        {"Press again to save and leave", "Pulsa otra vez para guardar y salir"},
        {"Hold the game while a menu is open.", "El juego se detiene mientras el menú está abierto."},
        {"Reset game", "Reiniciar el juego"},
        {"Reset the emulated machine.", "Vuelve a empezar desde el encendido."},
        {"Back to main menu", "Volver al menú principal"},
        {"Select twice within 3 seconds to leave the game.",
         "Púlsalo dos veces en 3 segundos para salir del juego."},
        // Shortcuts (KAMO's own rows below)
        {"Game menu (alone and online)", "Menú del juego (solo y online)"},
        {"Game menu on a gamepad (or click a stick)", "Menú del juego con mando (o pulsa un stick)"},
        {"Full screen", "Pantalla completa"},
        {"Quick save to slot 1-9", "Guardado rápido en la ranura 1-9"},
        {"Load slot 2-9", "Cargar la ranura 2-9"},
        {"Pause", "Pausa"},
        {"Fast forward while held", "Acelerar mientras la mantienes"},
        {"Show FPS (and the connection, online)", "Mostrar FPS (y la conexión, online)"},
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
    {"kamo.shortcut.pad", "Start + Select", "Game menu on a gamepad (or click a stick)"},
    {"kamo.shortcut.full", "Alt + Enter", "Full screen"},
    {"kamo.shortcut.save", "Shift + F1..F9", "Quick save to slot 1-9"},
    {"kamo.shortcut.load", "F2..F9", "Load slot 2-9"},
    {"kamo.shortcut.pause", "Shift + P", "Pause"},
    {"kamo.shortcut.fast", "Tab", "Fast forward while held"},
    {"kamo.shortcut.fps", "F", "Show FPS (and the connection, online)"},
};

RecompRuntimeUiItem g_items[std::size(kShortcuts)];

int menu_action(const char* key) {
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

    for (std::size_t i = 0; i < std::size(kShortcuts); ++i) {
        RecompRuntimeUiItem& item = g_items[i];
        item = {};
        item.key = kShortcuts[i].key;
        item.section = "Shortcuts";
        item.label = kShortcuts[i].keys;
        item.description = kShortcuts[i].what;
        item.type = RECOMP_RUNTIME_UI_ACTION;
    }
    options.ui_extra_items = g_items;
    options.ui_extra_item_count = std::size(g_items);
    options.ui_action = menu_action;
    options.ui_changed = menu_changed;
}

}  // namespace kamo
