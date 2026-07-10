#pragma once

#include "fe/binary_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace fe::gba {

struct PointerRun {
    std::size_t offset{};
    std::size_t count{};
};

[[nodiscard]] bool is_valid_rom_pointer(const fe::BinaryReader& reader, std::uint32_t value);

[[nodiscard]] std::vector<PointerRun> scan_pointer_runs(
    const fe::BinaryReader& reader,
    std::size_t offset,
    std::size_t length,
    std::size_t min_run
);

} // namespace fe::gba

