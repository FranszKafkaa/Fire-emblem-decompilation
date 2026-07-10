#include "fe/gba/lz77.hpp"

#include <stdexcept>

namespace fe::gba {
namespace {

constexpr std::uint8_t kLz77Header = 0x10;
constexpr std::size_t kMaxDecompressedSize = 4 * 1024 * 1024;

std::uint32_t read_decompressed_size(const fe::BinaryReader& reader, std::size_t offset)
{
    return static_cast<std::uint32_t>(reader.read_u8(offset + 1))
        | (static_cast<std::uint32_t>(reader.read_u8(offset + 2)) << 8)
        | (static_cast<std::uint32_t>(reader.read_u8(offset + 3)) << 16);
}

} // namespace

bool has_lz77_header(const fe::BinaryReader& reader, std::size_t offset)
{
    if (offset + 4 > reader.size()) {
        return false;
    }

    if (reader.read_u8(offset) != kLz77Header) {
        return false;
    }

    const auto decompressed_size = read_decompressed_size(reader, offset);
    return decompressed_size > 0 && decompressed_size <= kMaxDecompressedSize;
}

Lz77Block decompress_lz77(const fe::BinaryReader& reader, std::size_t offset)
{
    if (!has_lz77_header(reader, offset)) {
        throw std::runtime_error("not a valid GBA LZ77 block header");
    }

    Lz77Block block;
    block.offset = offset;
    block.decompressed_size = read_decompressed_size(reader, offset);
    block.bytes.reserve(block.decompressed_size);

    std::size_t cursor = offset + 4;
    while (block.bytes.size() < block.decompressed_size) {
        const auto flags = reader.read_u8(cursor++);

        for (int bit = 7; bit >= 0 && block.bytes.size() < block.decompressed_size; --bit) {
            if ((flags & (1u << bit)) == 0) {
                block.bytes.push_back(reader.read_u8(cursor++));
                continue;
            }

            const auto first = reader.read_u8(cursor++);
            const auto second = reader.read_u8(cursor++);
            const std::size_t length = static_cast<std::size_t>(first >> 4) + 3;
            const std::size_t displacement =
                (static_cast<std::size_t>(first & 0x0F) << 8) | second;
            const std::size_t distance = displacement + 1;

            if (distance > block.bytes.size()) {
                throw std::runtime_error("invalid GBA LZ77 back-reference");
            }

            for (std::size_t i = 0; i < length && block.bytes.size() < block.decompressed_size; ++i) {
                block.bytes.push_back(block.bytes[block.bytes.size() - distance]);
            }
        }
    }

    block.compressed_size = cursor - offset;
    return block;
}

} // namespace fe::gba

