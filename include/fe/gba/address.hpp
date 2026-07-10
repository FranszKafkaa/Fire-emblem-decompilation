#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace fe::gba {

constexpr std::uint32_t kRomBase = 0x08000000;
constexpr std::uint32_t kRomMirrorEnd = 0x0A000000;

[[nodiscard]] constexpr bool is_rom_address(std::uint32_t address) noexcept
{
    return address >= kRomBase && address < kRomMirrorEnd;
}

[[nodiscard]] constexpr std::optional<std::size_t> rom_offset(std::uint32_t address) noexcept
{
    if (!is_rom_address(address)) {
        return std::nullopt;
    }

    return static_cast<std::size_t>(address - kRomBase);
}

[[nodiscard]] constexpr std::uint32_t rom_address(std::size_t offset) noexcept
{
    return kRomBase + static_cast<std::uint32_t>(offset);
}

} // namespace fe::gba

