#include "fe/binary_reader.hpp"
#include "fe/gba/pointer_scan.hpp"
#include "fe/gba/rom.hpp"

#include <SDL.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 540;
constexpr std::size_t kInitialScanLength = 0x100000;
constexpr std::size_t kInitialScanMinRun = 8;

struct AnalysisResult {
    std::filesystem::path rom_path;
    std::string target_id;
    std::size_t rom_size{};
    std::size_t pointer_run_count{};
    bool target_ok{};
    std::string message = "Drop a Fire Emblem GBA ROM into this window";
};

struct AppState {
    AnalysisResult analysis;
    bool has_rom{};
    bool has_error{};
};

void set_status_title(SDL_Window* window, const AppState& state)
{
    std::ostringstream title;
    title << "Fire Emblem Native Decomp - " << state.analysis.message;
    SDL_SetWindowTitle(window, title.str().c_str());
}

AnalysisResult analyze_rom(const std::filesystem::path& path)
{
    auto rom = fe::gba::Rom::load(path);
    const fe::BinaryReader reader(rom.bytes());
    const auto scan_length = std::min(kInitialScanLength, rom.size());
    const auto pointer_runs = fe::gba::scan_pointer_runs(
        reader,
        0,
        scan_length,
        kInitialScanMinRun
    );

    AnalysisResult result;
    result.rom_path = path;
    result.target_id = rom.target_id();
    result.rom_size = rom.size();
    result.pointer_run_count = pointer_runs.size();
    result.target_ok = rom.is_expected_target_rom();

    std::ostringstream message;
    if (result.target_ok) {
        message << "ROM OK: " << result.target_id << ", "
                << result.pointer_run_count << " pointer runs found";
    } else {
        message << "Wrong ROM: " << result.target_id
                << " is not AE7E01 Rev.0";
    }

    result.message = message.str();
    return result;
}

void fill_rect(SDL_Renderer* renderer, SDL_Rect rect, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

void draw_rect(SDL_Renderer* renderer, SDL_Rect rect, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawRect(renderer, &rect);
}

void draw_drop_zone(SDL_Renderer* renderer, const AppState& state)
{
    const SDL_Color background{18, 20, 22, 255};
    const SDL_Color panel{34, 38, 42, 255};
    const SDL_Color border_idle{118, 132, 146, 255};
    const SDL_Color border_ok{84, 185, 129, 255};
    const SDL_Color border_error{214, 88, 88, 255};
    const SDL_Color accent{76, 141, 245, 255};

    fill_rect(renderer, SDL_Rect{0, 0, kWindowWidth, kWindowHeight}, background);

    const SDL_Rect panel_rect{120, 80, 720, 360};
    fill_rect(renderer, panel_rect, panel);

    SDL_Color border = border_idle;
    if (state.has_error) {
        border = border_error;
    } else if (state.has_rom) {
        border = border_ok;
    }

    for (int inset = 0; inset < 4; ++inset) {
        draw_rect(
            renderer,
            SDL_Rect{
                panel_rect.x + inset,
                panel_rect.y + inset,
                panel_rect.w - inset * 2,
                panel_rect.h - inset * 2
            },
            border
        );
    }

    const SDL_Rect cartridge{430, 155, 100, 130};
    fill_rect(renderer, cartridge, SDL_Color{54, 61, 68, 255});
    draw_rect(renderer, cartridge, border);
    fill_rect(renderer, SDL_Rect{450, 180, 60, 24}, accent);
    fill_rect(renderer, SDL_Rect{448, 248, 12, 18}, SDL_Color{23, 26, 30, 255});
    fill_rect(renderer, SDL_Rect{474, 248, 12, 18}, SDL_Color{23, 26, 30, 255});
    fill_rect(renderer, SDL_Rect{500, 248, 12, 18}, SDL_Color{23, 26, 30, 255});

    const int bars = state.has_rom ? 10 : 4;
    for (int i = 0; i < 10; ++i) {
        const SDL_Color bar_color = i < bars ? border : SDL_Color{62, 68, 74, 255};
        fill_rect(renderer, SDL_Rect{300 + i * 38, 335, 24, 48}, bar_color);
    }

    if (state.has_error) {
        fill_rect(renderer, SDL_Rect{120, 456, 720, 12}, border_error);
    } else if (state.has_rom) {
        fill_rect(renderer, SDL_Rect{120, 456, 720, 12}, border_ok);
    } else {
        fill_rect(renderer, SDL_Rect{120, 456, 260, 12}, accent);
    }
}

void handle_rom_drop(SDL_Window* window, AppState& state, const char* dropped_path)
{
    try {
        state.analysis = analyze_rom(dropped_path);
        state.has_rom = state.analysis.target_ok;
        state.has_error = !state.analysis.target_ok;
    } catch (const std::exception& error) {
        state.has_rom = false;
        state.has_error = true;
        state.analysis.message = std::string("Error: ") + error.what();
    }

    set_status_title(window, state);
}

} // namespace

int main(int argc, char** argv)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Fire Emblem Native Decomp - Drop a ROM",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        kWindowWidth,
        kWindowHeight,
        SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!renderer) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    AppState state;
    set_status_title(window, state);

    if (argc == 2) {
        handle_rom_drop(window, state, argv[1]);
    }

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            } else if (event.type == SDL_DROPFILE) {
                handle_rom_drop(window, state, event.drop.file);
                SDL_free(event.drop.file);
            }
        }

        draw_drop_zone(renderer, state);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

