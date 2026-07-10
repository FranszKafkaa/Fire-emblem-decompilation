#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>

namespace fe {

class BinaryReader {
public:
    explicit BinaryReader(std::span<const std::uint8_t> bytes) noexcept
        : bytes_(bytes)
    {
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return bytes_.size();
    }

    [[nodiscard]] std::uint8_t read_u8(std::size_t offset) const
    {
        require_range(offset, 1);
        return bytes_[offset];
    }

    [[nodiscard]] std::uint16_t read_u16_le(std::size_t offset) const
    {
        require_range(offset, 2);
        return static_cast<std::uint16_t>(bytes_[offset])
            | static_cast<std::uint16_t>(bytes_[offset + 1] << 8);
    }

    [[nodiscard]] std::uint32_t read_u32_le(std::size_t offset) const
    {
        require_range(offset, 4);
        return static_cast<std::uint32_t>(bytes_[offset])
            | (static_cast<std::uint32_t>(bytes_[offset + 1]) << 8)
            | (static_cast<std::uint32_t>(bytes_[offset + 2]) << 16)
            | (static_cast<std::uint32_t>(bytes_[offset + 3]) << 24);
    }

    [[nodiscard]] std::string read_ascii(std::size_t offset, std::size_t length) const
    {
        require_range(offset, length);

        std::string value;
        value.reserve(length);

        for (std::size_t i = 0; i < length; ++i) {
            const auto c = static_cast<char>(bytes_[offset + i]);
            if (c == '\0') {
                break;
            }
            value.push_back(c);
        }

        return value;
    }

    [[nodiscard]] std::span<const std::uint8_t> slice(std::size_t offset, std::size_t length) const
    {
        require_range(offset, length);
        return bytes_.subspan(offset, length);
    }

private:
    void require_range(std::size_t offset, std::size_t length) const
    {
        if (offset > bytes_.size() || length > bytes_.size() - offset) {
            throw std::out_of_range("binary read outside input range");
        }
    }

    std::span<const std::uint8_t> bytes_;
};

} // namespace fe

