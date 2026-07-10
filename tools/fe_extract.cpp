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
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

void print_usage(const char* exe)
{
    std::cerr
        << "usage:\n"
        << "  " << exe << " <rom> pointer-runs <start> <length> <min-run> <out.json>\n"
        << "  " << exe << " <rom> table-probe <table-offset> <count> <samples> <preview-bytes> <out.json>\n";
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

void write_hex_string(std::ostream& output, std::uint64_t value, int width)
{
    output << "\"0x" << std::hex << std::uppercase << std::setw(width) << std::setfill('0')
           << value << std::dec << std::nouppercase << "\"";
}

std::string json_escape(std::string_view value)
{
    std::string escaped;
    escaped.reserve(value.size());

    for (const char c : value) {
        switch (c) {
        case '\\':
            escaped += "\\\\";
            break;
        case '"':
            escaped += "\\\"";
            break;
        case '\n':
            escaped += "\\n";
            break;
        case '\r':
            escaped += "\\r";
            break;
        case '\t':
            escaped += "\\t";
            break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                escaped += '.';
            } else {
                escaped.push_back(c);
            }
            break;
        }
    }

    return escaped;
}

std::string ascii_preview(std::span<const std::uint8_t> bytes)
{
    std::string preview;
    preview.reserve(bytes.size());

    for (const auto byte : bytes) {
        preview.push_back(std::isprint(byte) ? static_cast<char>(byte) : '.');
    }

    return preview;
}

double printable_ratio(std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return 0.0;
    }

    std::size_t printable = 0;
    for (const auto byte : bytes) {
        if (std::isprint(byte) || byte == '\n' || byte == '\r' || byte == '\t') {
            ++printable;
        }
    }

    return static_cast<double>(printable) / static_cast<double>(bytes.size());
}

bool is_lz77_candidate(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < 4 || bytes[0] != 0x10) {
        return false;
    }

    const std::uint32_t decompressed_size = static_cast<std::uint32_t>(bytes[1])
        | (static_cast<std::uint32_t>(bytes[2]) << 8)
        | (static_cast<std::uint32_t>(bytes[3]) << 16);

    return decompressed_size > 0 && decompressed_size <= 0x200000;
}

double thumb_control_flow_ratio(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < 2) {
        return 0.0;
    }

    std::size_t halfword_count = 0;
    std::size_t control_flow_count = 0;

    for (std::size_t i = 0; i + 1 < bytes.size(); i += 2) {
        const auto halfword = static_cast<std::uint16_t>(
            static_cast<std::uint16_t>(bytes[i])
            | (static_cast<std::uint16_t>(bytes[i + 1]) << 8)
        );
        const auto high = static_cast<std::uint8_t>(halfword >> 8);
        ++halfword_count;

        const bool conditional_branch = high >= 0xD0 && high <= 0xDF;
        const bool unconditional_branch = high >= 0xE0 && high <= 0xE7;
        const bool long_branch_or_call = high >= 0xF0;
        const bool push_pop = high >= 0xB4 && high <= 0xBD;

        if (conditional_branch || unconditional_branch || long_branch_or_call || push_pop) {
            ++control_flow_count;
        }
    }

    return static_cast<double>(control_flow_count) / static_cast<double>(halfword_count);
}

bool is_likely_thumb_code(std::span<const std::uint8_t> bytes)
{
    return thumb_control_flow_ratio(bytes) >= 0.15;
}

void write_byte_array(std::ostream& output, std::span<const std::uint8_t> bytes)
{
    output << '[';
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i != 0) {
            output << ", ";
        }
        write_hex_string(output, bytes[i], 2);
    }
    output << ']';
}

void write_pointer_runs_json(
    const std::filesystem::path& output_path,
    const fe::gba::Rom& rom,
    std::size_t start,
    std::size_t length,
    std::size_t min_run,
    const std::vector<fe::gba::PointerRun>& runs
)
{
    if (!output_path.parent_path().empty()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to open output file: " + output_path.string());
    }

    const auto& spec = fe::gba::target_rom_spec();

    output << "{\n";
    output << "  \"rom\": {\n";
    output << "    \"target_id\": \"" << rom.target_id() << "\",\n";
    output << "    \"expected_target_id\": \"" << spec.game_code << spec.maker_code
           << " Rev." << static_cast<int>(spec.software_version) << "\",\n";
    output << "    \"size\": " << rom.size() << ",\n";
    output << "    \"fnv1a64\": ";
    write_hex_string(output, rom.fnv1a64(), 16);
    output << "\n";
    output << "  },\n";
    output << "  \"scan\": {\n";
    output << "    \"start_offset\": ";
    write_hex_string(output, start, 6);
    output << ",\n";
    output << "    \"start_address\": ";
    write_hex_string(output, fe::gba::rom_address(start), 8);
    output << ",\n";
    output << "    \"length\": ";
    write_hex_string(output, length, 6);
    output << ",\n";
    output << "    \"min_run\": " << min_run << "\n";
    output << "  },\n";
    output << "  \"pointer_runs\": [\n";

    for (std::size_t i = 0; i < runs.size(); ++i) {
        const auto& run = runs[i];
        output << "    {\n";
        output << "      \"offset\": ";
        write_hex_string(output, run.offset, 6);
        output << ",\n";
        output << "      \"address\": ";
        write_hex_string(output, fe::gba::rom_address(run.offset), 8);
        output << ",\n";
        output << "      \"count\": " << run.count << ",\n";
        output << "      \"byte_length\": " << run.count * 4 << "\n";
        output << "    }";
        if (i + 1 != runs.size()) {
            output << ',';
        }
        output << '\n';
    }

    output << "  ]\n";
    output << "}\n";
}

void write_table_probe_json(
    const std::filesystem::path& output_path,
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader,
    std::size_t table_offset,
    std::size_t count,
    std::size_t samples,
    std::size_t preview_bytes
)
{
    if (!output_path.parent_path().empty()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to open output file: " + output_path.string());
    }

    const auto sample_count = std::min(count, samples);
    std::size_t valid_pointer_count = 0;
    std::size_t lz77_candidate_count = 0;
    std::size_t likely_thumb_code_count = 0;
    double printable_ratio_sum = 0.0;
    double thumb_control_flow_ratio_sum = 0.0;

    struct Entry {
        std::size_t index{};
        std::size_t pointer_offset{};
        std::uint32_t pointer_value{};
        std::optional<std::size_t> target_offset;
        std::span<const std::uint8_t> preview;
        double printable{};
        double thumb_control_flow{};
        bool lz77_candidate{};
        bool likely_thumb_code{};
    };

    std::vector<Entry> entries;
    entries.reserve(sample_count);

    for (std::size_t i = 0; i < sample_count; ++i) {
        const auto pointer_offset = table_offset + i * 4;
        const auto pointer_value = reader.read_u32_le(pointer_offset);
        const auto target_offset = fe::gba::rom_offset(pointer_value);

        Entry entry;
        entry.index = i;
        entry.pointer_offset = pointer_offset;
        entry.pointer_value = pointer_value;
        entry.target_offset = target_offset;

        if (target_offset && *target_offset < reader.size()) {
            ++valid_pointer_count;
            const auto available = reader.size() - *target_offset;
            entry.preview = reader.slice(*target_offset, std::min(preview_bytes, available));
            entry.printable = printable_ratio(entry.preview);
            entry.thumb_control_flow = thumb_control_flow_ratio(entry.preview);
            entry.lz77_candidate = is_lz77_candidate(entry.preview);
            entry.likely_thumb_code = is_likely_thumb_code(entry.preview);
            printable_ratio_sum += entry.printable;
            thumb_control_flow_ratio_sum += entry.thumb_control_flow;
            if (entry.lz77_candidate) {
                ++lz77_candidate_count;
            }
            if (entry.likely_thumb_code) {
                ++likely_thumb_code_count;
            }
        }

        entries.push_back(entry);
    }

    output << "{\n";
    output << "  \"rom\": {\n";
    output << "    \"target_id\": \"" << rom.target_id() << "\",\n";
    output << "    \"fnv1a64\": ";
    write_hex_string(output, rom.fnv1a64(), 16);
    output << "\n";
    output << "  },\n";
    output << "  \"table\": {\n";
    output << "    \"offset\": ";
    write_hex_string(output, table_offset, 6);
    output << ",\n";
    output << "    \"address\": ";
    write_hex_string(output, fe::gba::rom_address(table_offset), 8);
    output << ",\n";
    output << "    \"count\": " << count << ",\n";
    output << "    \"sample_count\": " << sample_count << ",\n";
    output << "    \"preview_bytes\": " << preview_bytes << "\n";
    output << "  },\n";
    output << "  \"summary\": {\n";
    output << "    \"valid_pointer_samples\": " << valid_pointer_count << ",\n";
    output << "    \"lz77_candidate_samples\": " << lz77_candidate_count << ",\n";
    output << "    \"likely_thumb_code_samples\": " << likely_thumb_code_count << ",\n";
    output << "    \"average_printable_ratio\": " << std::fixed << std::setprecision(3)
           << (valid_pointer_count == 0 ? 0.0 : printable_ratio_sum / valid_pointer_count)
           << std::defaultfloat << ",\n";
    output << "    \"average_thumb_control_flow_ratio\": " << std::fixed << std::setprecision(3)
           << (valid_pointer_count == 0 ? 0.0 : thumb_control_flow_ratio_sum / valid_pointer_count)
           << std::defaultfloat << "\n";
    output << "  },\n";
    output << "  \"entries\": [\n";

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        output << "    {\n";
        output << "      \"index\": " << entry.index << ",\n";
        output << "      \"pointer_offset\": ";
        write_hex_string(output, entry.pointer_offset, 6);
        output << ",\n";
        output << "      \"pointer_value\": ";
        write_hex_string(output, entry.pointer_value, 8);
        output << ",\n";
        output << "      \"target_offset\": ";
        if (entry.target_offset) {
            write_hex_string(output, *entry.target_offset, 6);
        } else {
            output << "null";
        }
        output << ",\n";
        output << "      \"target_address\": ";
        if (entry.target_offset) {
            write_hex_string(output, fe::gba::rom_address(*entry.target_offset), 8);
        } else {
            output << "null";
        }
        output << ",\n";
        output << "      \"lz77_candidate\": " << (entry.lz77_candidate ? "true" : "false") << ",\n";
        output << "      \"likely_thumb_code\": " << (entry.likely_thumb_code ? "true" : "false") << ",\n";
        output << "      \"printable_ratio\": " << std::fixed << std::setprecision(3)
               << entry.printable << std::defaultfloat << ",\n";
        output << "      \"thumb_control_flow_ratio\": " << std::fixed << std::setprecision(3)
               << entry.thumb_control_flow << std::defaultfloat << ",\n";
        output << "      \"ascii_preview\": \"" << json_escape(ascii_preview(entry.preview)) << "\",\n";
        output << "      \"bytes\": ";
        write_byte_array(output, entry.preview);
        output << "\n";
        output << "    }";
        if (i + 1 != entries.size()) {
            output << ',';
        }
        output << '\n';
    }

    output << "  ]\n";
    output << "}\n";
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
        if (!rom.is_expected_target_rom()) {
            throw std::runtime_error("ROM is not the expected target; run fe_dump check-target");
        }

        const std::string_view command = argv[2];
        const fe::BinaryReader reader(rom.bytes());

        if (command == "pointer-runs") {
            if (argc != 7) {
                print_usage(argv[0]);
                return 2;
            }

            const auto start = parse_offset(argv[3], rom.size());
            const auto length = parse_u32(argv[4]);
            const auto min_run = parse_u32(argv[5]);
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }
            if (!min_run || *min_run == 0) {
                throw std::runtime_error("invalid min-run: " + std::string(argv[5]));
            }

            const auto runs = fe::gba::scan_pointer_runs(reader, start, *length, *min_run);
            write_pointer_runs_json(argv[6], rom, start, *length, *min_run, runs);

            std::cout << "wrote " << runs.size() << " pointer runs to " << argv[6] << '\n';
            return 0;
        }

        if (command == "table-probe") {
            if (argc != 8) {
                print_usage(argv[0]);
                return 2;
            }

            const auto table_offset = parse_offset(argv[3], rom.size());
            const auto count = parse_u32(argv[4]);
            const auto samples = parse_u32(argv[5]);
            const auto preview_bytes = parse_u32(argv[6]);
            if (!count || *count == 0) {
                throw std::runtime_error("invalid count: " + std::string(argv[4]));
            }
            if (!samples || *samples == 0) {
                throw std::runtime_error("invalid samples: " + std::string(argv[5]));
            }
            if (!preview_bytes || *preview_bytes == 0) {
                throw std::runtime_error("invalid preview-bytes: " + std::string(argv[6]));
            }

            write_table_probe_json(
                argv[7],
                rom,
                reader,
                table_offset,
                *count,
                *samples,
                *preview_bytes
            );

            std::cout << "wrote table probe to " << argv[7] << '\n';
            return 0;
        }

        print_usage(argv[0]);
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
