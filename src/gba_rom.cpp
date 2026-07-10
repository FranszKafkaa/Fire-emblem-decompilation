#include "fe/gba/rom.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>

namespace fe::gba {
namespace {

constexpr std::size_t kHeaderSize = 0xC0;
constexpr std::size_t kNintendoLogoOffset = 0x04;
constexpr std::size_t kNintendoLogoSize = 156;
constexpr std::uint64_t kTargetFnv1a64 = 0xF1194373E24C9BF0ull;

constexpr std::array<std::uint8_t, kNintendoLogoSize> kNintendoLogo = {
    0x24, 0xFF, 0xAE, 0x51, 0x69, 0x9A, 0xA2, 0x21, 0x3D, 0x84, 0x82, 0x0A,
    0x84, 0xE4, 0x09, 0xAD, 0x11, 0x24, 0x8B, 0x98, 0xC0, 0x81, 0x7F, 0x21,
    0xA3, 0x52, 0xBE, 0x19, 0x93, 0x09, 0xCE, 0x20, 0x10, 0x46, 0x4A, 0x4A,
    0xF8, 0x27, 0x31, 0xEC, 0x58, 0xC7, 0xE8, 0x33, 0x82, 0xE3, 0xCE, 0xBF,
    0x85, 0xF4, 0xDF, 0x94, 0xCE, 0x4B, 0x09, 0xC1, 0x94, 0x56, 0x8A, 0xC0,
    0x13, 0x72, 0xA7, 0xFC, 0x9F, 0x84, 0x4D, 0x73, 0xA3, 0xCA, 0x9A, 0x61,
    0x58, 0x97, 0xA3, 0x27, 0xFC, 0x03, 0x98, 0x76, 0x23, 0x1D, 0xC7, 0x61,
    0x03, 0x04, 0xAE, 0x56, 0xBF, 0x38, 0x84, 0x00, 0x40, 0xA7, 0x0E, 0xFD,
    0xFF, 0x52, 0xFE, 0x03, 0x6F, 0x95, 0x30, 0xF1, 0x97, 0xFB, 0xC0, 0x85,
    0x60, 0xD6, 0x80, 0x25, 0xA9, 0x63, 0xBE, 0x03, 0x01, 0x4E, 0x38, 0xE2,
    0xF9, 0xA2, 0x34, 0xFF, 0xBB, 0x3E, 0x03, 0x44, 0x78, 0x00, 0x90, 0xCB,
    0x88, 0x11, 0x3A, 0x94, 0x65, 0xC0, 0x7C, 0x63, 0x87, 0xF0, 0x3C, 0xAF,
    0xD6, 0x25, 0xE4, 0x8B, 0x38, 0x0A, 0xAC, 0x72, 0x21, 0xD4, 0xF8, 0x07,
};

std::uint32_t read_u32_le(const std::vector<std::uint8_t> &bytes,
                          std::size_t offset) {
  return static_cast<std::uint32_t>(bytes.at(offset)) |
         (static_cast<std::uint32_t>(bytes.at(offset + 1)) << 8) |
         (static_cast<std::uint32_t>(bytes.at(offset + 2)) << 16) |
         (static_cast<std::uint32_t>(bytes.at(offset + 3)) << 24);
}

std::string read_ascii_field(const std::vector<std::uint8_t> &bytes,
                             std::size_t offset, std::size_t size) {
  std::string value;
  value.reserve(size);

  for (std::size_t i = 0; i < size; ++i) {
    const auto c = static_cast<char>(bytes.at(offset + i));
    if (c == '\0') {
      break;
    }
    value.push_back(c);
  }

  return value;
}

Header parse_header(const std::vector<std::uint8_t> &bytes) {
  Header header;
  header.entry_point = read_u32_le(bytes, 0x00);
  header.title = read_ascii_field(bytes, 0xA0, 12);
  header.game_code = read_ascii_field(bytes, 0xAC, 4);
  header.maker_code = read_ascii_field(bytes, 0xB0, 2);
  header.fixed_value = bytes.at(0xB2);
  header.unit_code = bytes.at(0xB3);
  header.device_type = bytes.at(0xB4);
  header.software_version = bytes.at(0xBC);
  header.complement_check = bytes.at(0xBD);
  return header;
}

} // namespace

const TargetRomSpec &target_rom_spec() noexcept {
  static constexpr TargetRomSpec spec{
      "FIREEMBLEME", "AE7E", "01", 0, 16 * 1024 * 1024, kTargetFnv1a64,
  };
  return spec;
}

Rom Rom::load(const std::filesystem::path &path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open ROM: " + path.string());
  }

  std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),
                                  std::istreambuf_iterator<char>()};

  if (bytes.size() < kHeaderSize) {
    throw std::runtime_error("file is too small to be a GBA ROM");
  }

  return Rom(std::move(bytes));
}

const Header &Rom::header() const noexcept { return header_; }

std::size_t Rom::size() const noexcept { return bytes_.size(); }

bool Rom::has_valid_nintendo_logo() const noexcept {
  return std::equal(kNintendoLogo.begin(), kNintendoLogo.end(),
                    bytes_.begin() + kNintendoLogoOffset);
}

bool Rom::has_valid_header_checksum() const noexcept {
  return header_.complement_check == expected_header_checksum();
}

bool Rom::is_expected_target_rom() const noexcept {
  const auto &spec = target_rom_spec();
  return has_valid_nintendo_logo() && has_valid_header_checksum() &&
         header_.title == spec.title && header_.game_code == spec.game_code &&
         header_.maker_code == spec.maker_code &&
         header_.software_version == spec.software_version &&
         bytes_.size() == spec.size && fnv1a64() == spec.fnv1a64;
}

std::uint8_t Rom::expected_header_checksum() const noexcept {
  std::uint8_t checksum = 0;
  for (std::size_t offset = 0xA0; offset <= 0xBC; ++offset) {
    checksum = static_cast<std::uint8_t>(checksum - bytes_[offset]);
  }

  return static_cast<std::uint8_t>(checksum - 0x19);
}

std::string Rom::product_code() const {
  return header_.game_code + header_.maker_code;
}

std::string Rom::target_id() const {
  return product_code() + " Rev." + std::to_string(header_.software_version);
}

std::uint64_t Rom::fnv1a64() const noexcept {
  std::uint64_t hash = 14695981039346656037ull;
  for (const auto byte : bytes_) {
    hash ^= byte;
    hash *= 1099511628211ull;
  }
  return hash;
}

std::span<const std::uint8_t> Rom::bytes() const noexcept { return bytes_; }

Rom::Rom(std::vector<std::uint8_t> bytes)
    : bytes_(std::move(bytes)), header_(parse_header(bytes_)) {}

} // namespace fe::gba
