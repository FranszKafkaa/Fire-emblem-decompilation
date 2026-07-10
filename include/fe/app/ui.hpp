#pragma once

#include "fe/app/rom_workflow.hpp"

#include <SDL.h>

#include <filesystem>

namespace fe::app {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 540;
constexpr SDL_Rect kOpenButtonRect{584, 18, 118, 32};
constexpr SDL_Rect kVerifyButtonRect{712, 18, 90, 32};
constexpr SDL_Rect kReportButtonRect{812, 18, 108, 32};

struct UiState {
    RomWorkflowResult analysis;
    PromotedDataVerification verification;
    SafeReportSummary report;
    std::filesystem::path derived_dir;
    bool has_rom{};
    bool has_error{};
    bool has_verification{};
    bool has_report{};
};

[[nodiscard]] bool contains_point(SDL_Rect rect, int x, int y) noexcept;
void draw_dashboard(SDL_Renderer* renderer, const UiState& state);

} // namespace fe::app
