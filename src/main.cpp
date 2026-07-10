#include "fe/app/ui.hpp"
#include "fe/app/rom_workflow.hpp"

#include <SDL.h>

#include <array>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <optional>
#include <sstream>
#include <string>

namespace {

using AppState = fe::app::UiState;

void set_status_title(SDL_Window* window, const AppState& state)
{
    std::ostringstream title;
    title << "Fire Emblem Native Decomp - " << state.analysis.message;
    SDL_SetWindowTitle(window, title.str().c_str());
}

std::optional<std::filesystem::path> choose_rom_file()
{
#if defined(__APPLE__)
    constexpr auto command = R"cmd(/usr/bin/osascript -e 'POSIX path of (choose file with prompt "Choose a GBA ROM")')cmd";
    FILE* pipe = popen(command, "r");
    if (pipe == nullptr) {
        return std::nullopt;
    }

    std::string output;
    std::array<char, 256> buffer{};
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        output += buffer.data();
    }

    const int exit_code = pclose(pipe);
    while (!output.empty() && (output.back() == '\n' || output.back() == '\r')) {
        output.pop_back();
    }

    if (exit_code != 0 || output.empty()) {
        return std::nullopt;
    }

    return std::filesystem::path(output);
#else
    return std::nullopt;
#endif
}

void handle_rom_drop(SDL_Window* window, AppState& state, const char* dropped_path)
{
    try {
        state.analysis = fe::app::load_rom_workflow(dropped_path, state.derived_dir);
        state.has_rom = state.analysis.target_ok;
        state.has_error = !state.analysis.ok();
        state.has_verification = false;
        state.has_report = false;
        state.verification = fe::app::PromotedDataVerification{};
        state.report = fe::app::SafeReportSummary{};
    } catch (const std::exception& error) {
        state.has_rom = false;
        state.has_error = true;
        state.analysis.issue = fe::app::WorkflowIssue::ReadError;
        state.analysis.message = std::string("Error: ") + error.what();
    }

    set_status_title(window, state);
}

void handle_report(SDL_Window* window, AppState& state)
{
    if (!state.has_rom || state.analysis.rom_path.empty()) {
        state.has_error = true;
        state.analysis.message = "Select a valid target ROM before report";
        set_status_title(window, state);
        return;
    }

    try {
        state.report = fe::app::build_safe_report_summary(state.analysis.rom_path, state.derived_dir);
        state.has_report = true;
        state.has_error = !state.report.ok;
        state.analysis.message = state.report.message;
    } catch (const std::exception& error) {
        state.has_report = false;
        state.has_error = true;
        state.analysis.issue = fe::app::WorkflowIssue::ReadError;
        state.analysis.message = std::string("Report error: ") + error.what();
    }

    set_status_title(window, state);
}

void handle_verify(SDL_Window* window, AppState& state)
{
    if (!state.has_rom || state.analysis.rom_path.empty()) {
        state.has_error = true;
        state.analysis.message = "Select a valid target ROM before verification";
        set_status_title(window, state);
        return;
    }

    try {
        state.verification = fe::app::verify_promoted_data(state.analysis.rom_path, state.derived_dir);
        state.has_verification = true;
        state.has_error = !state.verification.ok;
        state.analysis.message = state.verification.message;
    } catch (const std::exception& error) {
        state.has_verification = false;
        state.has_error = true;
        state.analysis.issue = fe::app::WorkflowIssue::ReadError;
        state.analysis.message = std::string("Verification error: ") + error.what();
    }

    set_status_title(window, state);
}

void handle_open_rom(SDL_Window* window, AppState& state)
{
    const auto selected_path = choose_rom_file();
    if (selected_path.has_value()) {
        handle_rom_drop(window, state, selected_path->string().c_str());
        return;
    }

    state.has_error = true;
    state.analysis.issue = fe::app::WorkflowIssue::ReadError;
    state.analysis.message = "No ROM selected or native file picker unavailable";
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
        fe::app::kWindowWidth,
        fe::app::kWindowHeight,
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
    if (SDL_RenderSetLogicalSize(renderer, fe::app::kWindowWidth, fe::app::kWindowHeight) != 0) {
        SDL_Log("SDL_RenderSetLogicalSize failed: %s", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    AppState state;
    state.derived_dir = fe::app::derived_dir_from_executable(argc > 0 ? argv[0] : nullptr);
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
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_o) {
                handle_open_rom(window, state);
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_v) {
                handle_verify(window, state);
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_r) {
                handle_report(window, state);
            } else if (
                event.type == SDL_MOUSEBUTTONUP
                && event.button.button == SDL_BUTTON_LEFT
                && fe::app::contains_point(fe::app::kOpenButtonRect, event.button.x, event.button.y)
            ) {
                handle_open_rom(window, state);
            } else if (
                event.type == SDL_MOUSEBUTTONUP
                && event.button.button == SDL_BUTTON_LEFT
                && fe::app::contains_point(fe::app::kVerifyButtonRect, event.button.x, event.button.y)
            ) {
                handle_verify(window, state);
            } else if (
                event.type == SDL_MOUSEBUTTONUP
                && event.button.button == SDL_BUTTON_LEFT
                && fe::app::contains_point(fe::app::kReportButtonRect, event.button.x, event.button.y)
            ) {
                handle_report(window, state);
            } else if (event.type == SDL_DROPFILE) {
                handle_rom_drop(window, state, event.drop.file);
                SDL_free(event.drop.file);
            }
        }

        fe::app::draw_dashboard(renderer, state);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
