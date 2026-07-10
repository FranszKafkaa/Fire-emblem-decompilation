#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fe::gba {

struct Header {
    std::uint32_t entry_point{};
    std::string title;
    std::string game_code;
    std::string maker_code;
    std::uint8_t fixed_value{};
    std::uint8_t unit_code{};
    std::uint8_t device_type{};
    std::uint8_t software_version{};
    std::uint8_t complement_check{};
};

struct TargetRomSpec {
    std::string_view title;
    std::string_view game_code;
    std::string_view maker_code;
    std::uint8_t software_version{};
    std::size_t size{};
    std::uint64_t fnv1a64{};
};

[[nodiscard]] const TargetRomSpec& target_rom_spec() noexcept;

class Rom {
public:
    static Rom load(const std::filesystem::path& path);

    [[nodiscard]] const Header& header() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool has_valid_nintendo_logo() const noexcept;
    [[nodiscard]] bool has_valid_header_checksum() const noexcept;
    [[nodiscard]] bool is_expected_target_rom() const noexcept;
    [[nodiscard]] std::uint8_t expected_header_checksum() const noexcept;
    [[nodiscard]] std::string product_code() const;
    [[nodiscard]] std::string target_id() const;
    [[nodiscard]] std::uint64_t fnv1a64() const noexcept;
    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept;

private:
    explicit Rom(std::vector<std::uint8_t> bytes);

    std::vector<std::uint8_t> bytes_;
    Header header_;
};

} // namespace fe::gba
