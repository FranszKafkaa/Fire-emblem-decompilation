#include "fe/app/ui.hpp"

#include <array>
#include <sstream>
#include <string>
#include <string_view>

namespace fe::app {
namespace {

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

const std::array<std::uint8_t, 7>& glyph_rows(char input) noexcept
{
    static constexpr std::array<std::uint8_t, 7> space{0, 0, 0, 0, 0, 0, 0};
    static constexpr std::array<std::uint8_t, 7> unknown{0x0E, 0x11, 0x01, 0x02, 0x04, 0, 0x04};

    switch (input) {
    case 'A': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}; return g; }
    case 'B': { static constexpr std::array<std::uint8_t, 7> g{0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}; return g; }
    case 'C': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}; return g; }
    case 'D': { static constexpr std::array<std::uint8_t, 7> g{0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}; return g; }
    case 'E': { static constexpr std::array<std::uint8_t, 7> g{0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}; return g; }
    case 'F': { static constexpr std::array<std::uint8_t, 7> g{0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}; return g; }
    case 'G': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E}; return g; }
    case 'H': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}; return g; }
    case 'I': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}; return g; }
    case 'J': { static constexpr std::array<std::uint8_t, 7> g{0x01, 0x01, 0x01, 0x01, 0x11, 0x11, 0x0E}; return g; }
    case 'K': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}; return g; }
    case 'L': { static constexpr std::array<std::uint8_t, 7> g{0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}; return g; }
    case 'M': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}; return g; }
    case 'N': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}; return g; }
    case 'O': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}; return g; }
    case 'P': { static constexpr std::array<std::uint8_t, 7> g{0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}; return g; }
    case 'Q': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}; return g; }
    case 'R': { static constexpr std::array<std::uint8_t, 7> g{0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}; return g; }
    case 'S': { static constexpr std::array<std::uint8_t, 7> g{0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}; return g; }
    case 'T': { static constexpr std::array<std::uint8_t, 7> g{0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}; return g; }
    case 'U': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}; return g; }
    case 'V': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}; return g; }
    case 'W': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}; return g; }
    case 'X': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}; return g; }
    case 'Y': { static constexpr std::array<std::uint8_t, 7> g{0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}; return g; }
    case 'Z': { static constexpr std::array<std::uint8_t, 7> g{0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}; return g; }
    case '0': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}; return g; }
    case '1': { static constexpr std::array<std::uint8_t, 7> g{0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}; return g; }
    case '2': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}; return g; }
    case '3': { static constexpr std::array<std::uint8_t, 7> g{0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}; return g; }
    case '4': { static constexpr std::array<std::uint8_t, 7> g{0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}; return g; }
    case '5': { static constexpr std::array<std::uint8_t, 7> g{0x1F, 0x10, 0x10, 0x1E, 0x01, 0x01, 0x1E}; return g; }
    case '6': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E}; return g; }
    case '7': { static constexpr std::array<std::uint8_t, 7> g{0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}; return g; }
    case '8': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}; return g; }
    case '9': { static constexpr std::array<std::uint8_t, 7> g{0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E}; return g; }
    case ':': { static constexpr std::array<std::uint8_t, 7> g{0, 0x04, 0x04, 0, 0x04, 0x04, 0}; return g; }
    case '.': { static constexpr std::array<std::uint8_t, 7> g{0, 0, 0, 0, 0, 0x0C, 0x0C}; return g; }
    case ',': { static constexpr std::array<std::uint8_t, 7> g{0, 0, 0, 0, 0x0C, 0x04, 0x08}; return g; }
    case '-': { static constexpr std::array<std::uint8_t, 7> g{0, 0, 0, 0x1F, 0, 0, 0}; return g; }
    case '_': { static constexpr std::array<std::uint8_t, 7> g{0, 0, 0, 0, 0, 0, 0x1F}; return g; }
    case '/': { static constexpr std::array<std::uint8_t, 7> g{0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}; return g; }
    case '(': { static constexpr std::array<std::uint8_t, 7> g{0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}; return g; }
    case ')': { static constexpr std::array<std::uint8_t, 7> g{0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}; return g; }
    case ' ': return space;
    default: return unknown;
    }
}

char uppercase_ascii(char value) noexcept
{
    if (value >= 'a' && value <= 'z') {
        return static_cast<char>(value - 'a' + 'A');
    }
    return value;
}

int text_width(std::string_view text, int scale) noexcept
{
    if (text.empty()) {
        return 0;
    }

    return static_cast<int>(text.size()) * 6 * scale - scale;
}

void draw_text(SDL_Renderer* renderer, int x, int y, std::string_view text, SDL_Color color, int scale)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

    int cursor_x = x;
    for (const auto raw : text) {
        const auto& rows = glyph_rows(uppercase_ascii(raw));
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((rows[row] & (1u << (4 - col))) == 0) {
                    continue;
                }
                SDL_Rect pixel{cursor_x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(renderer, &pixel);
            }
        }
        cursor_x += 6 * scale;
    }
}

void draw_centered_text(
    SDL_Renderer* renderer,
    SDL_Rect bounds,
    std::string_view text,
    SDL_Color color,
    int scale
)
{
    const int x = bounds.x + (bounds.w - text_width(text, scale)) / 2;
    const int y = bounds.y + (bounds.h - 7 * scale) / 2;
    draw_text(renderer, x, y, text, color, scale);
}

std::string short_path(const std::filesystem::path& path)
{
    if (path.empty()) {
        return "NO ROM SELECTED";
    }

    return path.filename().string();
}

std::string yes_no(bool value)
{
    return value ? "OK" : "WAIT";
}

std::string format_size(std::size_t bytes)
{
    std::ostringstream output;
    output << bytes << " BYTES";
    return output.str();
}

std::string fit_text(std::string text, std::size_t max_chars)
{
    if (text.size() <= max_chars) {
        return text;
    }
    if (max_chars <= 3) {
        return text.substr(0, max_chars);
    }

    text.resize(max_chars - 3);
    text += "...";
    return text;
}

void draw_button(
    SDL_Renderer* renderer,
    SDL_Rect rect,
    std::string_view label,
    SDL_Color fill,
    SDL_Color border,
    SDL_Color label_color
)
{
    fill_rect(renderer, rect, fill);
    draw_rect(renderer, rect, border);
    draw_centered_text(renderer, rect, label, label_color, 2);
}

void draw_panel(SDL_Renderer* renderer, SDL_Rect rect, SDL_Color fill, SDL_Color border)
{
    fill_rect(renderer, rect, fill);
    draw_rect(renderer, rect, border);
}

void draw_status_card(
    SDL_Renderer* renderer,
    SDL_Rect rect,
    std::string_view title,
    bool passed,
    std::string_view detail,
    SDL_Color fill,
    SDL_Color active_fill,
    SDL_Color border,
    SDL_Color ok,
    SDL_Color idle,
    SDL_Color text
)
{
    fill_rect(renderer, rect, passed ? active_fill : fill);
    draw_rect(renderer, rect, passed ? ok : border);
    draw_text(renderer, rect.x + 24, rect.y + 22, title, text, 2);
    draw_text(renderer, rect.x + 24, rect.y + 54, yes_no(passed), passed ? ok : idle, 3);
    draw_text(renderer, rect.x + 24, rect.y + 84, detail, text, 2);
}

} // namespace

bool contains_point(SDL_Rect rect, int x, int y) noexcept
{
    return x >= rect.x
        && y >= rect.y
        && x < rect.x + rect.w
        && y < rect.y + rect.h;
}

void draw_dashboard(SDL_Renderer* renderer, const UiState& state)
{
    const SDL_Color background{20, 18, 16, 255};
    const SDL_Color top_bar{30, 28, 25, 255};
    const SDL_Color panel{39, 37, 33, 255};
    const SDL_Color panel_alt{47, 45, 40, 255};
    const SDL_Color line{79, 74, 66, 255};
    const SDL_Color idle{121, 113, 101, 255};
    const SDL_Color ok{74, 158, 112, 255};
    const SDL_Color error{196, 74, 62, 255};
    const SDL_Color warn{221, 166, 73, 255};
    const SDL_Color accent{153, 61, 51, 255};
    const SDL_Color accent_light{218, 119, 88, 255};
    const SDL_Color text{236, 232, 222, 255};
    const SDL_Color muted_text{166, 158, 145, 255};

    SDL_Color state_color = idle;
    if (state.has_error) {
        state_color = error;
    } else if (state.has_rom && (!state.analysis.metadata_ok || !state.analysis.trig_ok)) {
        state_color = warn;
    } else if (state.has_rom) {
        state_color = ok;
    }

    fill_rect(renderer, SDL_Rect{0, 0, kWindowWidth, kWindowHeight}, background);
    fill_rect(renderer, SDL_Rect{0, 0, kWindowWidth, 68}, top_bar);
    fill_rect(renderer, SDL_Rect{0, 66, kWindowWidth, 2}, accent);

    draw_text(renderer, 32, 18, "FIRE EMBLEM NATIVE DECOMP", text, 3);
    draw_text(renderer, 34, 46, "AE7E01 WORKSPACE", muted_text, 2);

    draw_button(renderer, kOpenButtonRect, "OPEN ROM", accent, accent_light, text);
    draw_button(renderer, kVerifyButtonRect, "VERIFY", state.has_rom ? panel_alt : panel, state.has_rom ? state_color : line, state.has_rom ? text : muted_text);
    draw_button(renderer, kReportButtonRect, "REPORT", state.has_rom ? panel_alt : panel, state.has_rom ? state_color : line, state.has_rom ? text : muted_text);

    const SDL_Rect import_panel{32, 92, 560, 246};
    draw_panel(renderer, import_panel, panel, line);
    fill_rect(renderer, SDL_Rect{32, 92, 6, 246}, state_color);

    draw_text(renderer, 58, 116, "ROM INPUT", muted_text, 2);
    draw_text(renderer, 58, 144, fit_text(short_path(state.analysis.rom_path), 34), text, 3);
    draw_text(renderer, 58, 182, fit_text(state.analysis.message, 49), state.has_error ? error : muted_text, 2);
    draw_text(renderer, 58, 222, "STATE: " + std::string(issue_label(state.analysis.issue)), state.has_error ? error : text, 2);
    draw_text(renderer, 58, 246, "SIZE: " + format_size(state.analysis.rom_size), muted_text, 2);
    draw_text(renderer, 58, 270, "ID: " + fit_text(state.analysis.target_id, 16), muted_text, 2);

    const SDL_Rect report_panel{616, 92, 312, 246};
    draw_panel(renderer, report_panel, panel, line);
    draw_text(renderer, 640, 116, "PROMOTED DATA", muted_text, 2);
    draw_text(renderer, 640, 150, "KNOWN TABLES", text, 2);
    draw_text(renderer, 850, 150, std::to_string(state.analysis.known_table_count), state_color, 2);
    draw_text(renderer, 640, 180, "CANDIDATES", text, 2);
    draw_text(renderer, 850, 180, std::to_string(state.analysis.candidate_range_count), state_color, 2);
    draw_text(renderer, 640, 210, "FIXTURES", text, 2);
    draw_text(renderer, 850, 210, std::to_string(state.analysis.trig_table_count), state_color, 2);
    draw_text(
        renderer,
        640,
        256,
        state.has_report ? "SAFE REPORT" : (state.has_verification ? "LAST VERIFY" : "VERIFY STATUS"),
        muted_text,
        2
    );
    draw_text(
        renderer,
        640,
        286,
        state.has_report
            ? std::to_string(state.report.pointer_run_count) + " RUNS 100% SCAN"
            : state.has_verification
            ? "VERIFY: " + yes_no(state.verification.ok)
                + " " + std::to_string(state.verification.checked_tables)
                + "T " + std::to_string(state.verification.checked_values) + "V"
            : "WAITING",
        state.has_verification ? state_color : muted_text,
        2
    );

    const SDL_Rect rom_card{32, 370, 278, 108};
    const SDL_Rect metadata_card{341, 370, 278, 108};
    const SDL_Rect fixtures_card{650, 370, 278, 108};

    draw_status_card(
        renderer,
        rom_card,
        "ROM",
        state.has_rom,
        state.has_rom ? "TARGET IDENTITY" : std::string(issue_label(state.analysis.issue)),
        panel,
        panel_alt,
        line,
        ok,
        idle,
        muted_text
    );
    draw_status_card(
        renderer,
        metadata_card,
        "METADATA",
        state.analysis.metadata_ok,
        state.analysis.metadata_ok ? "MANIFEST MATCH" : std::string(issue_label(state.analysis.issue)),
        panel,
        panel_alt,
        line,
        ok,
        idle,
        muted_text
    );
    draw_status_card(
        renderer,
        fixtures_card,
        "FIXTURES",
        state.analysis.trig_ok,
        state.analysis.trig_ok ? "ENGINE DATA" : std::string(issue_label(state.analysis.issue)),
        panel,
        panel_alt,
        line,
        ok,
        idle,
        muted_text
    );

    fill_rect(renderer, SDL_Rect{32, 510, 896, 8}, state_color);
}

} // namespace fe::app
