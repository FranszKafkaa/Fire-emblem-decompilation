#include "fe/binary_reader.hpp"
#include "fe/gba/address.hpp"
#include "fe/gba/pointer_scan.hpp"
#include "fe/gba/rom.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string_view>

namespace {

void print_usage(const char* exe)
{
    std::cerr
        << "usage:\n"
        << "  " << exe << " <rom> header\n"
        << "  " << exe << " <rom> check-target\n"
        << "  " << exe << " <rom> dump <offset-or-gba-address> <length>\n"
        << "  " << exe << " <rom> ptr <offset-or-gba-address> [count]\n"
        << "  " << exe << " <rom> scan-ptrs <offset-or-gba-address> <length> [min-run]\n";
}

std::optional<std::uint32_t> parse_u32(std::string_view text)
{
    int base = 10;
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.remove_prefix(2);
        base = 16;
    }

    std::uint32_t value = 0;
    const auto* begin = text.data();
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(begin, end, value, base);
    if (result.ec != std::errc{} || result.ptr != end) {
        return std::nullopt;
    }

    return value;
}

std::size_t parse_offset(std::string_view text, std::size_t rom_size)
{
    const auto value = parse_u32(text);
    if (!value) {
        throw std::runtime_error("invalid number: " + std::string(text));
    }

    std::size_t offset = *value;
    if (const auto converted = fe::gba::rom_offset(*value)) {
        offset = *converted;
    }

    if (offset >= rom_size) {
        throw std::runtime_error("offset is outside ROM");
    }

    return offset;
}

void print_header(const fe::gba::Rom& rom)
{
    const auto& header = rom.header();

    std::cout << "size: " << rom.size() << " bytes\n";
    std::cout << "title: " << header.title << '\n';
    std::cout << "game code: " << header.game_code << '\n';
    std::cout << "maker code: " << header.maker_code << '\n';
    std::cout << "product code: " << rom.product_code() << '\n';
    std::cout << "target id: " << rom.target_id() << '\n';
    std::cout << "software version: " << static_cast<int>(header.software_version) << '\n';
    std::cout << "entry point: 0x" << std::hex << std::setw(8) << std::setfill('0')
              << header.entry_point << std::dec << '\n';
    std::cout << "checksum: 0x" << std::hex << std::setw(2)
              << static_cast<int>(header.complement_check)
              << " expected 0x" << std::setw(2)
              << static_cast<int>(rom.expected_header_checksum()) << std::dec << '\n';
    std::cout << "fnv1a64: 0x" << std::hex << std::setw(16) << rom.fnv1a64() << std::dec << '\n';
    std::cout << "valid logo: " << (rom.has_valid_nintendo_logo() ? "yes" : "no") << '\n';
    std::cout << "valid checksum: " << (rom.has_valid_header_checksum() ? "yes" : "no") << '\n';
    std::cout << "expected target: " << (rom.is_expected_target_rom() ? "yes" : "no") << '\n';
}

void check_target(const fe::gba::Rom& rom)
{
    const auto& spec = fe::gba::target_rom_spec();
    const auto& header = rom.header();

    std::cout << "expected target: " << spec.game_code << spec.maker_code
              << " Rev." << static_cast<int>(spec.software_version) << '\n';
    std::cout << "actual target: " << rom.target_id() << '\n';

    const bool title_ok = header.title == spec.title;
    const bool game_code_ok = header.game_code == spec.game_code;
    const bool maker_code_ok = header.maker_code == spec.maker_code;
    const bool version_ok = header.software_version == spec.software_version;
    const bool size_ok = rom.size() == spec.size;
    const bool hash_ok = rom.fnv1a64() == spec.fnv1a64;

    std::cout << "title: " << (title_ok ? "ok" : "mismatch") << '\n';
    std::cout << "game code: " << (game_code_ok ? "ok" : "mismatch") << '\n';
    std::cout << "maker code: " << (maker_code_ok ? "ok" : "mismatch") << '\n';
    std::cout << "software version: " << (version_ok ? "ok" : "mismatch") << '\n';
    std::cout << "size: " << (size_ok ? "ok" : "mismatch") << '\n';
    std::cout << "fnv1a64: " << (hash_ok ? "ok" : "mismatch") << '\n';
    std::cout << "nintendo logo: " << (rom.has_valid_nintendo_logo() ? "ok" : "invalid") << '\n';
    std::cout << "header checksum: " << (rom.has_valid_header_checksum() ? "ok" : "invalid") << '\n';
    std::cout << "result: " << (rom.is_expected_target_rom() ? "ok" : "not target") << '\n';
}

void dump_bytes(const fe::BinaryReader& reader, std::size_t offset, std::size_t length)
{
    const auto end = std::min(reader.size(), offset + length);

    for (std::size_t row = offset; row < end; row += 16) {
        const auto row_end = std::min(end, row + 16);

        std::cout << "0x" << std::hex << std::setw(6) << std::setfill('0') << row
                  << "  ";

        for (std::size_t i = row; i < row + 16; ++i) {
            if (i < row_end) {
                std::cout << std::setw(2) << static_cast<int>(reader.read_u8(i)) << ' ';
            } else {
                std::cout << "   ";
            }
        }

        std::cout << " |";
        for (std::size_t i = row; i < row_end; ++i) {
            const auto byte = reader.read_u8(i);
            std::cout << (std::isprint(byte) ? static_cast<char>(byte) : '.');
        }
        std::cout << "|\n";
    }

    std::cout << std::dec;
}

void dump_pointers(const fe::BinaryReader& reader, std::size_t offset, std::size_t count)
{
    for (std::size_t index = 0; index < count; ++index) {
        const auto current = offset + index * 4;
        const auto value = reader.read_u32_le(current);
        const auto target = fe::gba::rom_offset(value);

        std::cout << "0x" << std::hex << std::setw(6) << std::setfill('0') << current
                  << "  0x" << std::setw(8) << value;

        if (target && *target < reader.size()) {
            std::cout << "  -> offset 0x" << std::setw(6) << *target;
        } else {
            std::cout << "  -> not a ROM pointer";
        }

        std::cout << '\n';
    }

    std::cout << std::dec;
}

void print_pointer_runs(
    const fe::BinaryReader& reader,
    std::size_t offset,
    std::size_t length,
    std::size_t min_run
)
{
    const auto runs = fe::gba::scan_pointer_runs(reader, offset, length, min_run);
    for (const auto& run : runs) {
        std::cout << "0x" << std::hex << std::setw(6) << std::setfill('0') << run.offset
                  << "  " << std::dec << run.count << " pointers\n";
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        print_usage(argv[0]);
        return 2;
    }

    try {
        const auto rom = fe::gba::Rom::load(argv[1]);
        const fe::BinaryReader reader(rom.bytes());
        const std::string_view command = argv[2];

        if (command == "header") {
            print_header(rom);
            return 0;
        }

        if (command == "check-target") {
            check_target(rom);
            return rom.is_expected_target_rom() ? 0 : 1;
        }

        if (command == "dump") {
            if (argc != 5) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            const auto length_value = parse_u32(argv[4]);
            if (!length_value) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }

            dump_bytes(reader, offset, *length_value);
            return 0;
        }

        if (command == "ptr") {
            if (argc != 4 && argc != 5) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            std::size_t count = 1;
            if (argc == 5) {
                const auto count_value = parse_u32(argv[4]);
                if (!count_value) {
                    throw std::runtime_error("invalid count: " + std::string(argv[4]));
                }
                count = *count_value;
            }
            dump_pointers(reader, offset, count);
            return 0;
        }

        if (command == "scan-ptrs") {
            if (argc != 5 && argc != 6) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            const auto length_value = parse_u32(argv[4]);
            if (!length_value) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }

            std::size_t min_run = 4;
            if (argc == 6) {
                const auto min_run_value = parse_u32(argv[5]);
                if (!min_run_value) {
                    throw std::runtime_error("invalid min-run: " + std::string(argv[5]));
                }
                min_run = *min_run_value;
            }

            print_pointer_runs(reader, offset, *length_value, min_run);
            return 0;
        }

        print_usage(argv[0]);
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
