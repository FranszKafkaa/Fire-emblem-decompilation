#pragma once

#include "fe/binary_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace fe::gba {

struct Lz77Block {
    std::size_t offset{};
    std::size_t compressed_size{};
    std::size_t decompressed_size{};
    std::vector<std::uint8_t> bytes;
};

[[nodiscard]] bool has_lz77_header(const fe::BinaryReader& reader, std::size_t offset);
[[nodiscard]] Lz77Block decompress_lz77(const fe::BinaryReader& reader, std::size_t offset);

} // namespace fe::gba

