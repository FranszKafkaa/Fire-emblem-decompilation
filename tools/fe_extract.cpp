#include "fe/binary_reader.hpp"
#include "fe/gba/address.hpp"
#include "fe/gba/lz77.hpp"
#include "fe/gba/pointer_scan.hpp"
#include "fe/gba/rom.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

void print_usage(const char* exe)
{
    std::cerr
        << "usage:\n"
        << "  " << exe << " <rom> pointer-runs <start> <length> <min-run> <out.json>\n"
        << "  " << exe << " <rom> table-probe <table-offset> <count> <samples> <preview-bytes> <out.json>\n"
        << "  " << exe << " <rom> rank-pointer-runs <start> <length> <min-run> <samples> <preview-bytes> <out.json>\n"
        << "  " << exe << " <rom> rank-pointer-runs-report <start> <length> <min-run> <samples> <preview-bytes> <top-count>\n"
        << "  " << exe << " <rom> u16-array <offset> <count> <name> <out.json>\n"
        << "  " << exe << " <rom> known-tables <out-dir>\n"
        << "  " << exe << " <rom> verify-known-tables <derived-dir>\n"
        << "  " << exe << " <rom> milestone1-report <derived-dir>\n"
        << "  " << exe << " <rom> lz77-info <offset>\n"
        << "  " << exe << " <rom> lz77-summary <offset>\n"
        << "  " << exe << " <rom> lz77-tile-summary <offset>\n"
        << "  " << exe << " <rom> scan-lz77 <start> <length> <min-decompressed-size>\n"
        << "  " << exe << " <rom> palette-summary <offset> <color-count>\n"
        << "  " << exe << " <rom> scan-palettes <start> <length> <color-count> <min-unique-colors> <require-zero-first>\n"
        << "  " << exe << " <rom> find-ptr <target-offset-or-address> <start> <length> <stride>\n"
        << "  " << exe << " <rom> find-u32 <value> <start> <length> <stride>\n"
        << "  " << exe << " <rom> ptr-table-summary <table-offset-or-address> <pointer-count> <preview-count>\n"
        << "  " << exe << " <rom> ptr-struct-summary <table-offset-or-address> <entry-count> <pointers-per-entry> <preview-entries>\n"
        << "  " << exe << " <rom> asset-table <table-offset-or-address> <entry-count>\n"
        << "  " << exe << " <rom> thumb-window <offset-or-address> <halfword-count>\n"
        << "  " << exe << " <rom> arm-window <offset-or-address> <word-count>\n";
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

std::uint32_t parse_rom_pointer_value(std::string_view text, std::size_t rom_size)
{
    const auto value = parse_u32(text);
    if (!value) {
        throw std::runtime_error("invalid number: " + std::string(text));
    }

    if (fe::gba::is_rom_address(*value)) {
        const auto offset = fe::gba::rom_offset(*value);
        if (!offset || *offset >= rom_size) {
            throw std::runtime_error("target address is outside ROM");
        }
        return *value;
    }

    if (*value >= rom_size) {
        throw std::runtime_error("target offset is outside ROM");
    }

    return fe::gba::rom_address(*value);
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

struct RankedPointerRun {
    fe::gba::PointerRun run;
    std::size_t sample_count{};
    std::size_t valid_pointer_samples{};
    std::size_t lz77_candidate_samples{};
    std::size_t likely_thumb_code_samples{};
    double average_printable_ratio{};
    double average_thumb_control_flow_ratio{};
    double data_likelihood_score{};
};

RankedPointerRun rank_pointer_run(
    const fe::BinaryReader& reader,
    fe::gba::PointerRun run,
    std::size_t samples,
    std::size_t preview_bytes
)
{
    RankedPointerRun ranked;
    ranked.run = run;
    ranked.sample_count = std::min(run.count, samples);

    double printable_ratio_sum = 0.0;
    double thumb_control_flow_ratio_sum = 0.0;

    for (std::size_t i = 0; i < ranked.sample_count; ++i) {
        const auto pointer_offset = run.offset + i * 4;
        const auto pointer_value = reader.read_u32_le(pointer_offset);
        const auto target_offset = fe::gba::rom_offset(pointer_value);

        if (!target_offset || *target_offset >= reader.size()) {
            continue;
        }

        ++ranked.valid_pointer_samples;
        const auto available = reader.size() - *target_offset;
        const auto preview = reader.slice(*target_offset, std::min(preview_bytes, available));
        const auto printable = printable_ratio(preview);
        const auto thumb_control_flow = thumb_control_flow_ratio(preview);

        printable_ratio_sum += printable;
        thumb_control_flow_ratio_sum += thumb_control_flow;

        if (is_lz77_candidate(preview)) {
            ++ranked.lz77_candidate_samples;
        }
        if (is_likely_thumb_code(preview)) {
            ++ranked.likely_thumb_code_samples;
        }
    }

    if (ranked.valid_pointer_samples > 0) {
        ranked.average_printable_ratio =
            printable_ratio_sum / static_cast<double>(ranked.valid_pointer_samples);
        ranked.average_thumb_control_flow_ratio =
            thumb_control_flow_ratio_sum / static_cast<double>(ranked.valid_pointer_samples);
    }

    const auto code_ratio = ranked.valid_pointer_samples == 0
        ? 1.0
        : static_cast<double>(ranked.likely_thumb_code_samples)
            / static_cast<double>(ranked.valid_pointer_samples);
    const auto lz77_ratio = ranked.valid_pointer_samples == 0
        ? 0.0
        : static_cast<double>(ranked.lz77_candidate_samples)
            / static_cast<double>(ranked.valid_pointer_samples);

    double score = 100.0;
    score -= code_ratio * 75.0;
    score -= ranked.average_thumb_control_flow_ratio * 60.0;
    score += lz77_ratio * 25.0;
    if (ranked.average_printable_ratio < 0.20) {
        score += 8.0;
    }
    if (ranked.run.count >= 32) {
        score += 5.0;
    }

    ranked.data_likelihood_score = std::clamp(score, 0.0, 100.0);
    return ranked;
}

std::vector<RankedPointerRun> make_ranked_pointer_runs(
    const fe::BinaryReader& reader,
    std::size_t start,
    std::size_t length,
    std::size_t min_run,
    std::size_t samples,
    std::size_t preview_bytes
)
{
    const auto runs = fe::gba::scan_pointer_runs(reader, start, length, min_run);
    std::vector<RankedPointerRun> ranked_runs;
    ranked_runs.reserve(runs.size());

    for (const auto& run : runs) {
        ranked_runs.push_back(rank_pointer_run(reader, run, samples, preview_bytes));
    }

    std::sort(ranked_runs.begin(), ranked_runs.end(), [](const auto& lhs, const auto& rhs) {
        if (lhs.data_likelihood_score != rhs.data_likelihood_score) {
            return lhs.data_likelihood_score > rhs.data_likelihood_score;
        }
        return lhs.run.count > rhs.run.count;
    });

    return ranked_runs;
}

void print_ranked_pointer_runs_report(
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader,
    std::size_t start,
    std::size_t length,
    std::size_t min_run,
    std::size_t samples,
    std::size_t preview_bytes,
    std::size_t top_count
)
{
    const auto ranked_runs = make_ranked_pointer_runs(
        reader,
        start,
        length,
        min_run,
        samples,
        preview_bytes
    );

    std::cout << "target: " << rom.target_id() << '\n';
    std::cout << "fnv1a64: 0x" << std::hex << std::uppercase << std::setw(16)
              << std::setfill('0') << rom.fnv1a64() << std::dec << '\n';
    std::cout << "scan start: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << start
              << " address=0x" << std::setw(8) << fe::gba::rom_address(start)
              << " length=0x" << std::setw(6) << length << std::dec << '\n';
    std::cout << "min run: " << min_run
              << " samples: " << samples
              << " preview bytes: " << preview_bytes << '\n';
    std::cout << "total ranked runs: " << ranked_runs.size() << '\n';
    std::cout << "top count: " << std::min(top_count, ranked_runs.size()) << '\n';

    for (std::size_t i = 0; i < ranked_runs.size() && i < top_count; ++i) {
        const auto& ranked = ranked_runs[i];
        std::cout << std::setfill(' ') << std::setw(3) << i + 1
                  << "  offset=0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << ranked.run.offset
                  << "  address=0x" << std::setw(8) << fe::gba::rom_address(ranked.run.offset)
                  << std::dec << std::setfill(' ')
                  << "  count=" << ranked.run.count
                  << "  score=" << std::fixed << std::setprecision(1)
                  << ranked.data_likelihood_score << std::defaultfloat
                  << "  valid=" << ranked.valid_pointer_samples << "/" << ranked.sample_count
                  << "  lz77=" << ranked.lz77_candidate_samples
                  << "  thumb=" << ranked.likely_thumb_code_samples
                  << "  printable=" << std::fixed << std::setprecision(3)
                  << ranked.average_printable_ratio
                  << "  thumb_cf=" << ranked.average_thumb_control_flow_ratio
                  << std::defaultfloat << '\n';
    }
}

void write_ranked_pointer_runs_json(
    const std::filesystem::path& output_path,
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader,
    std::size_t start,
    std::size_t length,
    std::size_t min_run,
    std::size_t samples,
    std::size_t preview_bytes
)
{
    if (!output_path.parent_path().empty()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    const auto ranked_runs = make_ranked_pointer_runs(
        reader,
        start,
        length,
        min_run,
        samples,
        preview_bytes
    );

    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to open output file: " + output_path.string());
    }

    output << "{\n";
    output << "  \"rom\": {\n";
    output << "    \"target_id\": \"" << rom.target_id() << "\",\n";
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
    output << "    \"min_run\": " << min_run << ",\n";
    output << "    \"samples_per_run\": " << samples << ",\n";
    output << "    \"preview_bytes\": " << preview_bytes << "\n";
    output << "  },\n";
    output << "  \"ranked_pointer_runs\": [\n";

    for (std::size_t i = 0; i < ranked_runs.size(); ++i) {
        const auto& ranked = ranked_runs[i];
        output << "    {\n";
        output << "      \"rank\": " << i + 1 << ",\n";
        output << "      \"offset\": ";
        write_hex_string(output, ranked.run.offset, 6);
        output << ",\n";
        output << "      \"address\": ";
        write_hex_string(output, fe::gba::rom_address(ranked.run.offset), 8);
        output << ",\n";
        output << "      \"count\": " << ranked.run.count << ",\n";
        output << "      \"sample_count\": " << ranked.sample_count << ",\n";
        output << "      \"valid_pointer_samples\": " << ranked.valid_pointer_samples << ",\n";
        output << "      \"lz77_candidate_samples\": " << ranked.lz77_candidate_samples << ",\n";
        output << "      \"likely_thumb_code_samples\": " << ranked.likely_thumb_code_samples << ",\n";
        output << "      \"average_printable_ratio\": " << std::fixed << std::setprecision(3)
               << ranked.average_printable_ratio << std::defaultfloat << ",\n";
        output << "      \"average_thumb_control_flow_ratio\": " << std::fixed << std::setprecision(3)
               << ranked.average_thumb_control_flow_ratio << std::defaultfloat << ",\n";
        output << "      \"data_likelihood_score\": " << std::fixed << std::setprecision(1)
               << ranked.data_likelihood_score << std::defaultfloat << "\n";
        output << "    }";
        if (i + 1 != ranked_runs.size()) {
            output << ',';
        }
        output << '\n';
    }

    output << "  ]\n";
    output << "}\n";
}

void write_u16_array_json(
    const std::filesystem::path& output_path,
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader,
    std::size_t offset,
    std::size_t count,
    std::string_view name
)
{
    if (!output_path.parent_path().empty()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to open output file: " + output_path.string());
    }

    output << "{\n";
    output << "  \"rom\": {\n";
    output << "    \"target_id\": \"" << rom.target_id() << "\",\n";
    output << "    \"fnv1a64\": ";
    write_hex_string(output, rom.fnv1a64(), 16);
    output << "\n";
    output << "  },\n";
    output << "  \"array\": {\n";
    output << "    \"name\": \"" << json_escape(name) << "\",\n";
    output << "    \"type\": \"u16_le\",\n";
    output << "    \"offset\": ";
    write_hex_string(output, offset, 6);
    output << ",\n";
    output << "    \"address\": ";
    write_hex_string(output, fe::gba::rom_address(offset), 8);
    output << ",\n";
    output << "    \"count\": " << count << ",\n";
    output << "    \"byte_length\": " << count * 2 << "\n";
    output << "  },\n";
    output << "  \"values\": [\n";

    for (std::size_t i = 0; i < count; ++i) {
        const auto value = reader.read_u16_le(offset + i * 2);
        output << "    {\n";
        output << "      \"index\": " << i << ",\n";
        output << "      \"offset\": ";
        write_hex_string(output, offset + i * 2, 6);
        output << ",\n";
        output << "      \"hex\": ";
        write_hex_string(output, value, 4);
        output << ",\n";
        output << "      \"value\": " << value << "\n";
        output << "    }";
        if (i + 1 != count) {
            output << ',';
        }
        output << '\n';
    }

    output << "  ]\n";
    output << "}\n";
}

struct KnownU16Array {
    std::string_view name;
    std::size_t offset{};
    std::size_t count{};
    std::string_view filename;
};

constexpr KnownU16Array kKnownU16Arrays[] = {
    {
        "engine_trig_sine_quarter_u12",
        0x0C5A48,
        64,
        "engine_trig_sine_quarter_u12.json",
    },
    {
        "engine_trig_cosine_quarter_u12",
        0x0C5AC8,
        64,
        "engine_trig_cosine_quarter_u12.json",
    },
};

void write_known_metadata_json(
    const std::filesystem::path& output_path,
    const fe::gba::Rom& rom
)
{
    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("failed to open output file: " + output_path.string());
    }

    output << "{\n";
    output << "  \"rom\": {\n";
    output << "    \"target_id\": \"" << rom.target_id() << "\",\n";
    output << "    \"fnv1a64\": ";
    write_hex_string(output, rom.fnv1a64(), 16);
    output << "\n";
    output << "  },\n";
    output << "  \"known_tables\": [\n";
    for (std::size_t i = 0; i < std::size(kKnownU16Arrays); ++i) {
        const auto& table = kKnownU16Arrays[i];
        output << "    {\n";
        output << "      \"name\": \"" << table.name << "\",\n";
        output << "      \"offset\": ";
        write_hex_string(output, table.offset, 6);
        output << ",\n";
        output << "      \"address\": ";
        write_hex_string(output, fe::gba::rom_address(table.offset), 8);
        output << ",\n";
        output << "      \"type\": \"u16_le\",\n";
        output << "      \"count\": " << table.count << ",\n";
        output << "      \"file\": \"" << table.filename << "\"\n";
        output << "    }";
        if (i + 1 != std::size(kKnownU16Arrays)) {
            output << ',';
        }
        output << '\n';
    }
    output << "  ],\n";
    output << "  \"candidate_ranges\": [\n";
    output << "    {\"name\":\"graphics_asset_table_12byte_candidates\",\"offset\":\"0xB91588\",\"address\":\"0x08B91588\",\"entry_count\":80,\"classification\":\"slot0_lz77_slot1_tsa_slot2_palette_like\"},\n";
    output << "    {\"name\":\"linear_lz77_asset_list_ba2084\",\"offset\":\"0xBA2084\",\"address\":\"0x08BA2084\",\"pointer_count\":102,\"classification\":\"linear_lz77_graphics_like\"},\n";
    output << "    {\"name\":\"mixed_asset_list_ba2264\",\"offset\":\"0xBA2264\",\"address\":\"0x08BA2264\",\"pointer_count\":99,\"classification\":\"mixed_lz77_and_bgr555_like\"},\n";
    output << "    {\"name\":\"mixed_asset_list_ba49dc\",\"offset\":\"0xBA49DC\",\"address\":\"0x08BA49DC\",\"pointer_count\":99,\"classification\":\"duplicate_or_alternate_mixed_lz77_and_bgr555_like\"},\n";
    output << "    {\"name\":\"linear_lz77_asset_list_ba29d8\",\"offset\":\"0xBA29D8\",\"address\":\"0x08BA29D8\",\"pointer_count\":88,\"classification\":\"linear_lz77_graphics_like\"},\n";
    output << "    {\"name\":\"mixed_asset_list_bdb3d0\",\"offset\":\"0xBDB3D0\",\"address\":\"0x08BDB3D0\",\"pointer_count\":69,\"classification\":\"mixed_graphics_palette_like\"},\n";
    output << "    {\"name\":\"mixed_asset_metadata_c9c9cc\",\"offset\":\"0xC9C9CC\",\"address\":\"0x08C9C9CC\",\"pointer_count\":246,\"classification\":\"mixed_structured_asset_metadata_candidate\"},\n";
    output << "    {\"name\":\"fixed_record_index_b901b0\",\"offset\":\"0xB901B0\",\"address\":\"0x08B901B0\",\"pointer_count\":256,\"classification\":\"index_to_0x48_byte_records\"}\n";
    output << "  ]\n";
    output << "}\n";
}

void write_known_tables(
    const std::filesystem::path& output_dir,
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader
)
{
    std::filesystem::create_directories(output_dir);

    for (const auto& table : kKnownU16Arrays) {
        write_u16_array_json(
            output_dir / table.filename,
            rom,
            reader,
            table.offset,
            table.count,
            table.name
        );
    }

    write_known_metadata_json(output_dir / "known_metadata.json", rom);
}

std::vector<char> read_file_bytes(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("failed to open file: " + path.string());
    }

    return {
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    };
}

bool files_equal(const std::filesystem::path& lhs, const std::filesystem::path& rhs)
{
    return read_file_bytes(lhs) == read_file_bytes(rhs);
}

bool verify_known_tables(
    const std::filesystem::path& derived_dir,
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader
)
{
    const auto temp_dir = std::filesystem::temp_directory_path()
        / "fe_native_decomp_known_tables_verify";
    std::filesystem::remove_all(temp_dir);
    std::filesystem::create_directories(temp_dir);

    write_known_tables(temp_dir, rom, reader);

    bool ok = true;
    for (const auto& table : kKnownU16Arrays) {
        const auto expected = temp_dir / table.filename;
        const auto actual = derived_dir / table.filename;
        const bool match = std::filesystem::exists(actual) && files_equal(expected, actual);

        std::cout << table.filename << ": " << (match ? "ok" : "mismatch") << '\n';
        ok = ok && match;
    }

    {
        const auto expected = temp_dir / "known_metadata.json";
        const auto actual = derived_dir / "known_metadata.json";
        const bool match = std::filesystem::exists(actual) && files_equal(expected, actual);

        std::cout << "known_metadata.json: " << (match ? "ok" : "mismatch") << '\n';
        ok = ok && match;
    }

    std::filesystem::remove_all(temp_dir);
    return ok;
}

void print_lz77_info(const fe::BinaryReader& reader, std::size_t offset)
{
    const auto block = fe::gba::decompress_lz77(reader, offset);

    std::cout << "offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << block.offset << std::dec << '\n';
    std::cout << "address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(block.offset) << std::dec << '\n';
    std::cout << "compressed size: " << block.compressed_size << " bytes\n";
    std::cout << "decompressed size: " << block.decompressed_size << " bytes\n";
}

std::uint64_t fnv1a64_bytes(std::span<const std::uint8_t> bytes)
{
    std::uint64_t hash = 14695981039346656037ull;
    for (const auto byte : bytes) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    return hash;
}

std::size_t unique_tile_count(std::span<const std::uint8_t> bytes, std::size_t tile_size)
{
    std::vector<std::uint64_t> hashes;
    hashes.reserve(bytes.size() / tile_size);

    for (std::size_t offset = 0; offset + tile_size <= bytes.size(); offset += tile_size) {
        hashes.push_back(fnv1a64_bytes(bytes.subspan(offset, tile_size)));
    }

    std::sort(hashes.begin(), hashes.end());
    return static_cast<std::size_t>(std::unique(hashes.begin(), hashes.end()) - hashes.begin());
}

std::size_t blank_tile_count(std::span<const std::uint8_t> bytes, std::size_t tile_size)
{
    std::size_t blank = 0;

    for (std::size_t offset = 0; offset + tile_size <= bytes.size(); offset += tile_size) {
        const auto tile = bytes.subspan(offset, tile_size);
        const bool all_zero = std::all_of(tile.begin(), tile.end(), [](std::uint8_t byte) {
            return byte == 0;
        });
        if (all_zero) {
            ++blank;
        }
    }

    return blank;
}

std::size_t used_4bpp_palette_indices(std::span<const std::uint8_t> bytes)
{
    bool used[16]{};

    for (const auto byte : bytes) {
        used[byte & 0x0F] = true;
        used[byte >> 4] = true;
    }

    return static_cast<std::size_t>(std::count(std::begin(used), std::end(used), true));
}

std::size_t used_8bpp_palette_indices(std::span<const std::uint8_t> bytes)
{
    bool used[256]{};

    for (const auto byte : bytes) {
        used[byte] = true;
    }

    return static_cast<std::size_t>(std::count(std::begin(used), std::end(used), true));
}

struct Bgr555Color {
    std::uint16_t raw{};
    std::uint8_t r{};
    std::uint8_t g{};
    std::uint8_t b{};
};

Bgr555Color decode_bgr555(std::uint16_t raw)
{
    const auto expand_5_to_8 = [](std::uint16_t value) {
        return static_cast<std::uint8_t>((value << 3) | (value >> 2));
    };

    Bgr555Color color;
    color.raw = raw;
    color.r = expand_5_to_8(raw & 0x1F);
    color.g = expand_5_to_8((raw >> 5) & 0x1F);
    color.b = expand_5_to_8((raw >> 10) & 0x1F);
    return color;
}

std::size_t unique_color_count(const fe::BinaryReader& reader, std::size_t offset, std::size_t count)
{
    std::vector<std::uint16_t> colors;
    colors.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        colors.push_back(reader.read_u16_le(offset + i * 2));
    }

    std::sort(colors.begin(), colors.end());
    return static_cast<std::size_t>(std::unique(colors.begin(), colors.end()) - colors.begin());
}

bool is_palette_candidate(
    const fe::BinaryReader& reader,
    std::size_t offset,
    std::size_t count,
    std::size_t min_unique_colors,
    bool require_zero_first
)
{
    if (offset + count * 2 > reader.size()) {
        return false;
    }

    if (require_zero_first && reader.read_u16_le(offset) != 0) {
        return false;
    }

    for (std::size_t i = 0; i < count; ++i) {
        if ((reader.read_u16_le(offset + i * 2) & 0x8000) != 0) {
            return false;
        }
    }

    return unique_color_count(reader, offset, count) >= min_unique_colors;
}

double shannon_entropy(std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return 0.0;
    }

    std::size_t counts[256]{};
    for (const auto byte : bytes) {
        ++counts[byte];
    }

    double entropy = 0.0;
    for (const auto count : counts) {
        if (count == 0) {
            continue;
        }
        const auto p = static_cast<double>(count) / static_cast<double>(bytes.size());
        entropy -= p * std::log2(p);
    }

    return entropy;
}

std::size_t unique_byte_count(std::span<const std::uint8_t> bytes)
{
    bool seen[256]{};
    std::size_t unique = 0;

    for (const auto byte : bytes) {
        if (!seen[byte]) {
            seen[byte] = true;
            ++unique;
        }
    }

    return unique;
}

void print_lz77_summary(const fe::BinaryReader& reader, std::size_t offset)
{
    const auto block = fe::gba::decompress_lz77(reader, offset);
    const std::span<const std::uint8_t> bytes(block.bytes);

    print_lz77_info(reader, offset);
    std::cout << "decompressed fnv1a64: 0x" << std::hex << std::uppercase << std::setw(16)
              << std::setfill('0') << fnv1a64_bytes(bytes) << std::dec << '\n';
    std::cout << "unique byte values: " << unique_byte_count(bytes) << '\n';
    std::cout << "shannon entropy: " << std::fixed << std::setprecision(3)
              << shannon_entropy(bytes) << std::defaultfloat << " bits/byte\n";
    std::cout << "fits 4bpp tiles: " << (bytes.size() % 32 == 0 ? "yes" : "no")
              << " (" << bytes.size() / 32 << " tiles if yes)\n";
    std::cout << "fits 8bpp tiles: " << (bytes.size() % 64 == 0 ? "yes" : "no")
              << " (" << bytes.size() / 64 << " tiles if yes)\n";
    std::cout << "fits u16 tilemap entries: " << (bytes.size() % 2 == 0 ? "yes" : "no")
              << " (" << bytes.size() / 2 << " entries if yes)\n";
}

void print_lz77_tile_summary(const fe::BinaryReader& reader, std::size_t offset)
{
    const auto block = fe::gba::decompress_lz77(reader, offset);
    const std::span<const std::uint8_t> bytes(block.bytes);

    print_lz77_summary(reader, offset);

    if (bytes.size() % 32 == 0) {
        const auto tile_count = bytes.size() / 32;
        std::cout << "4bpp tile count: " << tile_count << '\n';
        std::cout << "4bpp unique tiles: " << unique_tile_count(bytes, 32) << '\n';
        std::cout << "4bpp blank tiles: " << blank_tile_count(bytes, 32) << '\n';
        std::cout << "4bpp used palette indices: " << used_4bpp_palette_indices(bytes)
                  << " / 16\n";
    }

    if (bytes.size() % 64 == 0) {
        const auto tile_count = bytes.size() / 64;
        std::cout << "8bpp tile count: " << tile_count << '\n';
        std::cout << "8bpp unique tiles: " << unique_tile_count(bytes, 64) << '\n';
        std::cout << "8bpp blank tiles: " << blank_tile_count(bytes, 64) << '\n';
        std::cout << "8bpp used palette indices: " << used_8bpp_palette_indices(bytes)
                  << " / 256\n";
    }
}

void scan_lz77(
    const fe::BinaryReader& reader,
    std::size_t start,
    std::size_t length,
    std::size_t min_decompressed_size
)
{
    const auto end = std::min(reader.size(), start + length);

    for (std::size_t offset = start; offset + 4 <= end; ++offset) {
        if (!fe::gba::has_lz77_header(reader, offset)) {
            continue;
        }

        try {
            const auto block = fe::gba::decompress_lz77(reader, offset);
            if (block.decompressed_size < min_decompressed_size) {
                continue;
            }

            std::cout << "0x" << std::hex << std::uppercase << std::setw(6)
                      << std::setfill('0') << block.offset
                      << "  0x" << std::setw(8) << fe::gba::rom_address(block.offset)
                      << std::dec
                      << "  compressed=" << block.compressed_size
                      << "  decompressed=" << block.decompressed_size << '\n';
        } catch (const std::exception&) {
        }
    }
}

void print_palette_summary(const fe::BinaryReader& reader, std::size_t offset, std::size_t count)
{
    std::size_t high_bit_set = 0;
    std::size_t zero_colors = 0;
    std::uint64_t r_sum = 0;
    std::uint64_t g_sum = 0;
    std::uint64_t b_sum = 0;

    std::cout << "offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << offset << std::dec << '\n';
    std::cout << "address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(offset) << std::dec << '\n';
    std::cout << "color count: " << count << '\n';
    std::cout << "byte length: " << count * 2 << '\n';

    for (std::size_t i = 0; i < count; ++i) {
        const auto raw = reader.read_u16_le(offset + i * 2);
        const auto color = decode_bgr555(raw);
        high_bit_set += (raw & 0x8000) != 0 ? 1 : 0;
        zero_colors += raw == 0 ? 1 : 0;
        r_sum += color.r;
        g_sum += color.g;
        b_sum += color.b;
    }

    const auto first = decode_bgr555(reader.read_u16_le(offset));
    std::cout << "unique colors: " << unique_color_count(reader, offset, count) << '\n';
    std::cout << "zero colors: " << zero_colors << '\n';
    std::cout << "high-bit-set colors: " << high_bit_set << '\n';
    std::cout << "first color raw: 0x" << std::hex << std::uppercase << std::setw(4)
              << std::setfill('0') << first.raw << std::dec
              << " rgb(" << static_cast<int>(first.r)
              << ", " << static_cast<int>(first.g)
              << ", " << static_cast<int>(first.b) << ")\n";
    std::cout << "average rgb: "
              << r_sum / count << ", "
              << g_sum / count << ", "
              << b_sum / count << '\n';
}

void scan_palettes(
    const fe::BinaryReader& reader,
    std::size_t start,
    std::size_t length,
    std::size_t color_count,
    std::size_t min_unique_colors,
    bool require_zero_first
)
{
    const auto end = std::min(reader.size(), start + length);
    const auto byte_length = color_count * 2;

    for (std::size_t offset = start; offset + byte_length <= end; offset += 2) {
        if (!is_palette_candidate(reader, offset, color_count, min_unique_colors, require_zero_first)) {
            continue;
        }

        const auto first = reader.read_u16_le(offset);
        std::cout << "0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << offset
                  << "  0x" << std::setw(8) << fe::gba::rom_address(offset)
                  << "  first=0x" << std::setw(4) << first << std::dec
                  << "  unique=" << unique_color_count(reader, offset, color_count) << '\n';
    }
}

void find_pointer_references(
    const fe::BinaryReader& reader,
    std::uint32_t target_pointer,
    std::size_t start,
    std::size_t length,
    std::size_t stride
)
{
    const auto end = std::min(reader.size(), start + length);
    std::size_t match_count = 0;

    for (std::size_t offset = start; offset + 4 <= end; offset += stride) {
        if (reader.read_u32_le(offset) != target_pointer) {
            continue;
        }

        std::cout << "0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << offset
                  << "  0x" << std::setw(8) << fe::gba::rom_address(offset)
                  << std::dec << '\n';
        ++match_count;
    }

    std::cout << "matches: " << match_count << '\n';
}

void find_u32_values(
    const fe::BinaryReader& reader,
    std::uint32_t target_value,
    std::size_t start,
    std::size_t length,
    std::size_t stride
)
{
    const auto end = std::min(reader.size(), start + length);
    std::size_t match_count = 0;

    for (std::size_t offset = start; offset + 4 <= end; offset += stride) {
        if (reader.read_u32_le(offset) != target_value) {
            continue;
        }

        std::cout << "0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << offset
                  << "  0x" << std::setw(8) << fe::gba::rom_address(offset)
                  << std::dec << '\n';
        ++match_count;
    }

    std::cout << "matches: " << match_count << '\n';
}

enum class AssetPointerKind {
    NonRom,
    Lz77,
    Palette16,
    PointerData,
    Unclassified,
};

struct AssetPointerClassification {
    AssetPointerKind kind{AssetPointerKind::Unclassified};
    std::optional<std::size_t> target_offset;
    std::size_t compressed_size{};
    std::size_t decompressed_size{};
};

AssetPointerClassification classify_asset_pointer(const fe::BinaryReader& reader, std::uint32_t value)
{
    AssetPointerClassification result;
    const auto target_offset = fe::gba::rom_offset(value);
    if (!target_offset || *target_offset >= reader.size()) {
        result.kind = AssetPointerKind::NonRom;
        return result;
    }

    result.target_offset = *target_offset;

    if (fe::gba::has_lz77_header(reader, *target_offset)) {
        try {
            const auto block = fe::gba::decompress_lz77(reader, *target_offset);
            result.kind = AssetPointerKind::Lz77;
            result.compressed_size = block.compressed_size;
            result.decompressed_size = block.decompressed_size;
            return result;
        } catch (const std::exception&) {
            result.kind = AssetPointerKind::Unclassified;
            return result;
        }
    }

    if (is_palette_candidate(reader, *target_offset, 16, 4, false)) {
        result.kind = AssetPointerKind::Palette16;
        return result;
    }

    if (*target_offset + 4 <= reader.size()) {
        const auto nested = reader.read_u32_le(*target_offset);
        if (fe::gba::is_rom_address(nested)) {
            result.kind = AssetPointerKind::PointerData;
            return result;
        }
    }

    result.kind = AssetPointerKind::Unclassified;
    return result;
}

AssetPointerKind print_asset_pointer_classification(const fe::BinaryReader& reader, std::uint32_t value)
{
    const auto classification = classify_asset_pointer(reader, value);
    if (!classification.target_offset) {
        std::cout << "non-rom";
        return classification.kind;
    }

    const auto target_offset = *classification.target_offset;
    std::cout << "ROM+0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << target_offset << std::dec;

    switch (classification.kind) {
    case AssetPointerKind::NonRom:
        std::cout << " non-rom";
        break;
    case AssetPointerKind::Lz77:
        std::cout << " lz77"
                  << " comp=" << classification.compressed_size
                  << " decomp=" << classification.decompressed_size;
        if (classification.decompressed_size % 32 == 0) {
            std::cout << " 4bpp_tiles=" << classification.decompressed_size / 32;
        }
        if (classification.decompressed_size % 64 == 0) {
            std::cout << " 8bpp_tiles=" << classification.decompressed_size / 64;
        }
        break;
    case AssetPointerKind::Palette16:
        std::cout << " bgr555-like16"
                  << " unique=" << unique_color_count(reader, target_offset, 16)
                  << " first=0x" << std::hex << std::uppercase << std::setw(4)
                  << std::setfill('0') << reader.read_u16_le(target_offset)
                  << std::dec;
        break;
    case AssetPointerKind::PointerData:
        std::cout << " pointer-data";
        break;
    case AssetPointerKind::Unclassified:
        std::cout << " unclassified";
        break;
    }

    return classification.kind;
}

void print_asset_table(const fe::BinaryReader& reader, std::size_t table_offset, std::size_t entry_count)
{
    constexpr std::size_t kPointersPerEntry = 3;
    constexpr std::size_t kEntrySize = kPointersPerEntry * 4;
    std::size_t lz77_count = 0;
    std::size_t palette_count = 0;
    std::size_t pointer_data_count = 0;
    std::size_t non_rom_count = 0;
    std::size_t unclassified_count = 0;

    std::cout << "table offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << table_offset << std::dec << '\n';
    std::cout << "table address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(table_offset) << std::dec << '\n';
    std::cout << "entry count: " << entry_count << '\n';
    std::cout << "assumed entry size: " << kEntrySize << " bytes (" << kPointersPerEntry
              << " pointers)\n";

    for (std::size_t entry = 0; entry < entry_count; ++entry) {
        const auto entry_offset = table_offset + entry * kEntrySize;
        if (entry_offset + kEntrySize > reader.size()) {
            break;
        }

        std::cout << "entry " << entry
                  << " offset=0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << entry_offset
                  << " address=0x" << std::setw(8) << fe::gba::rom_address(entry_offset)
                  << std::dec << '\n';

        for (std::size_t slot = 0; slot < kPointersPerEntry; ++slot) {
            const auto slot_offset = entry_offset + slot * 4;
            const auto value = reader.read_u32_le(slot_offset);
            std::cout << "  slot" << slot
                      << " @0x" << std::hex << std::uppercase << std::setw(6)
                      << std::setfill('0') << slot_offset
                      << " = 0x" << std::setw(8) << value << "  ";
            const auto kind = print_asset_pointer_classification(reader, value);
            switch (kind) {
            case AssetPointerKind::NonRom:
                ++non_rom_count;
                break;
            case AssetPointerKind::Lz77:
                ++lz77_count;
                break;
            case AssetPointerKind::Palette16:
                ++palette_count;
                break;
            case AssetPointerKind::PointerData:
                ++pointer_data_count;
                break;
            case AssetPointerKind::Unclassified:
                ++unclassified_count;
                break;
            }
            std::cout << std::dec << '\n';
        }
    }

    std::cout << "summary:"
              << " lz77=" << lz77_count
              << " bgr555-like16=" << palette_count
              << " pointer-data=" << pointer_data_count
              << " non-rom=" << non_rom_count
              << " unclassified=" << unclassified_count
              << '\n';
}

void print_pointer_table_summary(
    const fe::BinaryReader& reader,
    std::size_t table_offset,
    std::size_t pointer_count,
    std::size_t preview_count
)
{
    std::size_t valid_rom_count = 0;
    std::size_t lz77_count = 0;
    std::size_t palette_count = 0;
    std::size_t pointer_data_count = 0;
    std::size_t non_rom_count = 0;
    std::size_t unclassified_count = 0;
    std::set<std::uint32_t> unique_rom_targets;
    std::map<std::size_t, std::size_t> lz77_decompressed_sizes;

    for (std::size_t i = 0; i < pointer_count; ++i) {
        const auto pointer_offset = table_offset + i * 4;
        if (pointer_offset + 4 > reader.size()) {
            break;
        }

        const auto value = reader.read_u32_le(pointer_offset);
        const auto target_offset = fe::gba::rom_offset(value);
        if (!target_offset || *target_offset >= reader.size()) {
            ++non_rom_count;
            continue;
        }

        ++valid_rom_count;
        unique_rom_targets.insert(value);

        if (fe::gba::has_lz77_header(reader, *target_offset)) {
            try {
                const auto block = fe::gba::decompress_lz77(reader, *target_offset);
                ++lz77_count;
                ++lz77_decompressed_sizes[block.decompressed_size];
                continue;
            } catch (const std::exception&) {
                ++unclassified_count;
                continue;
            }
        }

        if (is_palette_candidate(reader, *target_offset, 16, 4, false)) {
            ++palette_count;
            continue;
        }

        if (*target_offset + 4 <= reader.size()) {
            const auto nested = reader.read_u32_le(*target_offset);
            if (fe::gba::is_rom_address(nested)) {
                ++pointer_data_count;
                continue;
            }
        }

        ++unclassified_count;
    }

    std::cout << "table offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << table_offset << std::dec << '\n';
    std::cout << "table address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(table_offset) << std::dec << '\n';
    std::cout << "pointer count: " << pointer_count << '\n';
    std::cout << "unique rom targets: " << unique_rom_targets.size() << '\n';
    std::cout << "summary:"
              << " valid-rom=" << valid_rom_count
              << " lz77=" << lz77_count
              << " bgr555-like16=" << palette_count
              << " pointer-data=" << pointer_data_count
              << " non-rom=" << non_rom_count
              << " unclassified=" << unclassified_count
              << '\n';

    if (!lz77_decompressed_sizes.empty()) {
        std::cout << "lz77 decompressed sizes:";
        for (const auto& [size, count] : lz77_decompressed_sizes) {
            std::cout << " " << size << "=" << count;
        }
        std::cout << '\n';
    }

    const auto shown = std::min(pointer_count, preview_count);
    if (shown == 0) {
        return;
    }

    std::cout << "preview entries: " << shown << '\n';
    for (std::size_t i = 0; i < shown; ++i) {
        const auto pointer_offset = table_offset + i * 4;
        if (pointer_offset + 4 > reader.size()) {
            break;
        }

        const auto value = reader.read_u32_le(pointer_offset);
        std::cout << "  [" << std::setw(3) << std::setfill(' ') << i << "]"
                  << " @0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << pointer_offset
                  << " = 0x" << std::setw(8) << value << "  ";
        print_asset_pointer_classification(reader, value);
        std::cout << std::dec << '\n';
    }
}

struct SlotSummary {
    std::size_t valid_rom{};
    std::size_t lz77{};
    std::size_t palette16{};
    std::size_t pointer_data{};
    std::size_t non_rom{};
    std::size_t unclassified{};
    std::set<std::uint32_t> unique_targets;
    std::map<std::size_t, std::size_t> lz77_decompressed_sizes;
};

void record_slot_summary(SlotSummary& summary, std::uint32_t value, const AssetPointerClassification& classification)
{
    if (classification.target_offset) {
        ++summary.valid_rom;
        summary.unique_targets.insert(value);
    }

    switch (classification.kind) {
    case AssetPointerKind::NonRom:
        ++summary.non_rom;
        break;
    case AssetPointerKind::Lz77:
        ++summary.lz77;
        ++summary.lz77_decompressed_sizes[classification.decompressed_size];
        break;
    case AssetPointerKind::Palette16:
        ++summary.palette16;
        break;
    case AssetPointerKind::PointerData:
        ++summary.pointer_data;
        break;
    case AssetPointerKind::Unclassified:
        ++summary.unclassified;
        break;
    }
}

void print_pointer_struct_summary(
    const fe::BinaryReader& reader,
    std::size_t table_offset,
    std::size_t entry_count,
    std::size_t pointers_per_entry,
    std::size_t preview_entries
)
{
    std::vector<SlotSummary> slot_summaries(pointers_per_entry);
    const auto entry_size = pointers_per_entry * 4;

    for (std::size_t entry = 0; entry < entry_count; ++entry) {
        const auto entry_offset = table_offset + entry * entry_size;
        if (entry_offset + entry_size > reader.size()) {
            break;
        }

        for (std::size_t slot = 0; slot < pointers_per_entry; ++slot) {
            const auto pointer_offset = entry_offset + slot * 4;
            const auto value = reader.read_u32_le(pointer_offset);
            const auto classification = classify_asset_pointer(reader, value);
            record_slot_summary(slot_summaries[slot], value, classification);
        }
    }

    std::cout << "table offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << table_offset << std::dec << '\n';
    std::cout << "table address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(table_offset) << std::dec << '\n';
    std::cout << "entry count: " << entry_count << '\n';
    std::cout << "pointers per entry: " << pointers_per_entry << '\n';
    std::cout << "entry size: " << entry_size << " bytes\n";

    for (std::size_t slot = 0; slot < slot_summaries.size(); ++slot) {
        const auto& summary = slot_summaries[slot];
        std::cout << "slot" << slot
                  << ": valid-rom=" << summary.valid_rom
                  << " unique=" << summary.unique_targets.size()
                  << " lz77=" << summary.lz77
                  << " bgr555-like16=" << summary.palette16
                  << " pointer-data=" << summary.pointer_data
                  << " non-rom=" << summary.non_rom
                  << " unclassified=" << summary.unclassified;

        if (!summary.lz77_decompressed_sizes.empty()) {
            std::cout << " lz77-sizes=";
            bool first = true;
            for (const auto& [size, count] : summary.lz77_decompressed_sizes) {
                if (!first) {
                    std::cout << ",";
                }
                std::cout << size << ":" << count;
                first = false;
            }
        }
        std::cout << '\n';
    }

    const auto shown_entries = std::min(entry_count, preview_entries);
    if (shown_entries == 0) {
        return;
    }

    std::cout << "preview entries: " << shown_entries << '\n';
    for (std::size_t entry = 0; entry < shown_entries; ++entry) {
        const auto entry_offset = table_offset + entry * entry_size;
        if (entry_offset + entry_size > reader.size()) {
            break;
        }

        std::cout << "entry " << entry
                  << " offset=0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << entry_offset
                  << " address=0x" << std::setw(8) << fe::gba::rom_address(entry_offset)
                  << std::dec << '\n';

        for (std::size_t slot = 0; slot < pointers_per_entry; ++slot) {
            const auto pointer_offset = entry_offset + slot * 4;
            const auto value = reader.read_u32_le(pointer_offset);
            std::cout << "  slot" << slot
                      << " @0x" << std::hex << std::uppercase << std::setw(6)
                      << std::setfill('0') << pointer_offset
                      << " = 0x" << std::setw(8) << value << "  ";
            print_asset_pointer_classification(reader, value);
            std::cout << std::dec << '\n';
        }
    }
}

const char* classify_thumb_halfword(std::uint16_t halfword)
{
    const auto high = static_cast<std::uint8_t>(halfword >> 8);

    if (high == 0xDF) {
        return "swi";
    }
    if (high >= 0xD0 && high <= 0xDF) {
        return "conditional-branch";
    }
    if (high >= 0xE0 && high <= 0xE7) {
        return "branch";
    }
    if (high >= 0xF0) {
        return "long-branch/call";
    }
    if (high >= 0xB4 && high <= 0xBD) {
        return "push/pop";
    }
    if ((halfword & 0xF800) == 0x4800) {
        return "ldr-literal";
    }
    if ((halfword & 0xF800) == 0x2000) {
        return "mov-imm";
    }
    if ((halfword & 0xF800) == 0x3000) {
        return "add/sub-imm";
    }
    if ((halfword & 0xFF87) == 0x4700) {
        return "bx/blx-reg";
    }
    if ((halfword & 0xFC00) == 0x4000) {
        return "alu";
    }
    if ((halfword & 0xF000) == 0x6000) {
        return "str/ldr";
    }
    if ((halfword & 0xF000) == 0x8000) {
        return "strh/ldrh";
    }

    return "other";
}

const char* gba_swi_name(std::uint8_t immediate)
{
    switch (immediate) {
    case 0x00:
        return "SoftReset";
    case 0x01:
        return "RegisterRamReset";
    case 0x05:
        return "VBlankIntrWait";
    case 0x06:
        return "Div";
    case 0x08:
        return "Sqrt";
    case 0x0B:
        return "CpuSet";
    case 0x0C:
        return "CpuFastSet";
    case 0x0E:
        return "BgAffineSet";
    case 0x0F:
        return "ObjAffineSet";
    case 0x11:
        return "LZ77UnCompWram";
    case 0x12:
        return "LZ77UnCompVram";
    case 0x13:
        return "HuffUnComp";
    case 0x14:
        return "RLUnCompWram";
    case 0x15:
        return "RLUnCompVram";
    case 0x19:
        return "SoundBias";
    case 0x25:
        return "MultiBoot";
    default:
        return nullptr;
    }
}

std::string classify_gba_address_value(std::uint32_t value, std::size_t rom_size)
{
    if (const auto offset = fe::gba::rom_offset(value)) {
        if (*offset < rom_size) {
            return "ROM+0x" + [&] {
                std::ostringstream stream;
                stream << std::hex << std::uppercase << std::setw(6) << std::setfill('0') << *offset;
                return stream.str();
            }();
        }
        return "ROM-outside-target";
    }
    if (value >= 0x02000000 && value < 0x02040000) {
        return "EWRAM";
    }
    if (value >= 0x03000000 && value < 0x03008000) {
        return "IWRAM";
    }
    if (value >= 0x04000000 && value < 0x04000400) {
        return "IO";
    }
    if (value >= 0x05000000 && value < 0x05000400) {
        return "PALRAM";
    }
    if (value >= 0x06000000 && value < 0x06018000) {
        return "VRAM";
    }
    if (value >= 0x07000000 && value < 0x07000400) {
        return "OAM";
    }
    return "literal";
}

void print_thumb_swi_detail(std::uint16_t halfword)
{
    if ((halfword & 0xFF00) != 0xDF00) {
        return;
    }

    const auto immediate = static_cast<std::uint8_t>(halfword & 0xFF);
    std::cout << "  swi=0x" << std::hex << std::uppercase << std::setw(2)
              << std::setfill('0') << static_cast<unsigned>(immediate);
    if (const auto* name = gba_swi_name(immediate)) {
        std::cout << " " << name;
    }
    std::cout << std::dec;
}

void print_thumb_basic_detail(std::uint16_t halfword)
{
    const auto rd = static_cast<unsigned>(halfword & 0x7);
    const auto rs = static_cast<unsigned>((halfword >> 3) & 0x7);
    const auto rn = static_cast<unsigned>((halfword >> 6) & 0x7);

    if ((halfword & 0xF800) == 0x0000) {
        const auto offset = static_cast<unsigned>((halfword >> 6) & 0x1F);
        std::cout << "  r" << rd << " = r" << rs << " << " << offset;
        return;
    }
    if ((halfword & 0xF800) == 0x0800) {
        const auto offset = static_cast<unsigned>((halfword >> 6) & 0x1F);
        std::cout << "  r" << rd << " = r" << rs << " >> " << offset;
        return;
    }
    if ((halfword & 0xF800) == 0x1000) {
        const auto offset = static_cast<unsigned>((halfword >> 6) & 0x1F);
        std::cout << "  r" << rd << " = asr(r" << rs << ", " << offset << ")";
        return;
    }
    if ((halfword & 0xF800) == 0x1800) {
        const bool subtract = (halfword & 0x0200) != 0;
        const bool immediate = (halfword & 0x0400) != 0;
        std::cout << "  r" << rd << " = r" << rs << (subtract ? " - " : " + ");
        if (immediate) {
            std::cout << rn;
        } else {
            std::cout << "r" << rn;
        }
        return;
    }
    if ((halfword & 0xF800) == 0x2000) {
        const auto immediate = static_cast<unsigned>(halfword & 0xFF);
        const auto destination = static_cast<unsigned>((halfword >> 8) & 0x7);
        std::cout << "  r" << destination << " = " << immediate;
        return;
    }
    if ((halfword & 0xF800) == 0x3000) {
        const auto immediate = static_cast<unsigned>(halfword & 0xFF);
        const auto destination = static_cast<unsigned>((halfword >> 8) & 0x7);
        std::cout << "  r" << destination << " += " << immediate;
        return;
    }
    if ((halfword & 0xF800) == 0x3800) {
        const auto immediate = static_cast<unsigned>(halfword & 0xFF);
        const auto destination = static_cast<unsigned>((halfword >> 8) & 0x7);
        std::cout << "  r" << destination << " -= " << immediate;
        return;
    }
    if ((halfword & 0xFF87) == 0x4700) {
        const auto high_source = static_cast<unsigned>((halfword >> 3) & 0x8);
        const auto source = static_cast<unsigned>((halfword >> 3) & 0x7) | high_source;
        std::cout << "  bx r" << source;
        return;
    }
    if ((halfword & 0xFE00) == 0x4400) {
        const auto high_source = static_cast<unsigned>((halfword >> 3) & 0x8);
        const auto high_destination = static_cast<unsigned>((halfword >> 4) & 0x8);
        const auto source = static_cast<unsigned>((halfword >> 3) & 0x7) | high_source;
        const auto destination = static_cast<unsigned>(halfword & 0x7) | high_destination;
        std::cout << "  r" << destination << " += r" << source;
        return;
    }
    if ((halfword & 0xFE00) == 0x4600) {
        const auto high_source = static_cast<unsigned>((halfword >> 3) & 0x8);
        const auto high_destination = static_cast<unsigned>((halfword >> 4) & 0x8);
        const auto source = static_cast<unsigned>((halfword >> 3) & 0x7) | high_source;
        const auto destination = static_cast<unsigned>(halfword & 0x7) | high_destination;
        std::cout << "  r" << destination << " = r" << source;
        return;
    }
    if ((halfword & 0xF200) == 0x5000) {
        const bool load = (halfword & 0x0800) != 0;
        const bool byte = (halfword & 0x0400) != 0;
        std::cout << "  " << (load ? "r" + std::to_string(rd) + " = " : "")
                  << (byte ? "byte" : "word")
                  << "[r" << rs << " + r" << rn << "]";
        if (!load) {
            std::cout << " = r" << rd;
        }
        return;
    }
    if ((halfword & 0xF800) == 0x6000 || (halfword & 0xF800) == 0x6800) {
        const bool load = (halfword & 0x0800) != 0;
        const auto offset = static_cast<unsigned>((halfword >> 6) & 0x1F) * 4;
        if (load) {
            std::cout << "  r" << rd << " = word[r" << rs << " + " << offset << "]";
        } else {
            std::cout << "  word[r" << rs << " + " << offset << "] = r" << rd;
        }
        return;
    }
    if ((halfword & 0xF800) == 0x7000 || (halfword & 0xF800) == 0x7800) {
        const bool load = (halfword & 0x0800) != 0;
        const auto offset = static_cast<unsigned>((halfword >> 6) & 0x1F);
        if (load) {
            std::cout << "  r" << rd << " = byte[r" << rs << " + " << offset << "]";
        } else {
            std::cout << "  byte[r" << rs << " + " << offset << "] = r" << rd;
        }
        return;
    }
    if ((halfword & 0xF800) == 0x8000 || (halfword & 0xF800) == 0x8800) {
        const bool load = (halfword & 0x0800) != 0;
        const auto offset = static_cast<unsigned>((halfword >> 6) & 0x1F) * 2;
        if (load) {
            std::cout << "  r" << rd << " = half[r" << rs << " + " << offset << "]";
        } else {
            std::cout << "  half[r" << rs << " + " << offset << "] = r" << rd;
        }
        return;
    }
}

std::uint32_t sign_extend_thumb_bl_offset(std::uint32_t offset)
{
    constexpr std::uint32_t sign_bit = 1u << 22;
    constexpr std::uint32_t value_mask = (1u << 23) - 1;
    offset &= value_mask;
    if ((offset & sign_bit) == 0) {
        return offset;
    }
    return offset | ~value_mask;
}

void print_thumb_literal_detail(
    const fe::BinaryReader& reader,
    std::size_t instruction_offset,
    std::uint16_t halfword
)
{
    if ((halfword & 0xF800) != 0x4800) {
        return;
    }

    const auto destination_register = static_cast<unsigned>((halfword >> 8) & 0x7);
    const auto immediate = static_cast<std::uint32_t>(halfword & 0xFF) * 4;
    const auto pc = fe::gba::rom_address(instruction_offset) + 4;
    const auto literal_address = (pc & ~std::uint32_t{3}) + immediate;
    const auto literal_offset = fe::gba::rom_offset(literal_address);

    std::cout << "  r" << destination_register
              << " <= [0x" << std::hex << std::uppercase << std::setw(8)
              << std::setfill('0') << literal_address << "]";

    if (!literal_offset || *literal_offset + 4 > reader.size()) {
        std::cout << " out-of-rom" << std::dec;
        return;
    }

    const auto value = reader.read_u32_le(*literal_offset);
    std::cout << " = 0x" << std::setw(8) << value
              << " (" << classify_gba_address_value(value, reader.size()) << ")"
              << std::dec;
}

void print_thumb_bl_detail(
    const fe::BinaryReader& reader,
    std::size_t instruction_offset,
    std::uint16_t halfword
)
{
    if ((halfword & 0xF800) != 0xF000 || instruction_offset + 4 > reader.size()) {
        return;
    }

    const auto next_halfword = reader.read_u16_le(instruction_offset + 2);
    if ((next_halfword & 0xF800) != 0xF800) {
        return;
    }

    const auto raw_offset = (static_cast<std::uint32_t>(halfword & 0x07FF) << 12)
        | (static_cast<std::uint32_t>(next_halfword & 0x07FF) << 1);
    const auto signed_offset = sign_extend_thumb_bl_offset(raw_offset);
    const auto target = fe::gba::rom_address(instruction_offset) + 4 + signed_offset;

    std::cout << "  target=0x" << std::hex << std::uppercase << std::setw(8)
              << std::setfill('0') << target
              << " (" << classify_gba_address_value(target, reader.size()) << ")"
              << std::dec;
}

void print_thumb_window(const fe::BinaryReader& reader, std::size_t offset, std::size_t halfword_count)
{
    std::cout << "offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << offset << std::dec << '\n';
    std::cout << "address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(offset) << std::dec << '\n';

    for (std::size_t i = 0; i < halfword_count; ++i) {
        const auto current = offset + i * 2;
        const auto halfword = reader.read_u16_le(current);
        std::cout << "0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << current
                  << "  0x" << std::setw(8) << fe::gba::rom_address(current)
                  << "  0x" << std::setw(4) << halfword
                  << "  " << classify_thumb_halfword(halfword);
        print_thumb_swi_detail(halfword);
        print_thumb_basic_detail(halfword);
        print_thumb_literal_detail(reader, current, halfword);
        print_thumb_bl_detail(reader, current, halfword);
        std::cout << std::dec << '\n';
    }
}

const char* classify_arm_word(std::uint32_t word)
{
    if ((word & 0x0FFFFFF0) == 0x012FFF10) {
        return "bx";
    }
    if ((word & 0x0F000000) == 0x0F000000) {
        return "swi";
    }
    if ((word & 0x0E000000) == 0x0A000000) {
        return (word & 0x01000000) != 0 ? "bl" : "b";
    }
    if ((word & 0x0E000090) == 0x00000090) {
        const bool load = (word & 0x00100000) != 0;
        const bool signed_transfer = (word & 0x00000040) != 0;
        const bool halfword = (word & 0x00000020) != 0;
        if (load && signed_transfer && halfword) {
            return "ldrsh";
        }
        if (load && signed_transfer) {
            return "ldrsb";
        }
        if (load && halfword) {
            return "ldrh";
        }
        if (halfword) {
            return "strh";
        }
        return "swap/multiply";
    }
    if ((word & 0x0C000000) == 0x04000000) {
        const bool load = (word & 0x00100000) != 0;
        const bool byte = (word & 0x00400000) != 0;
        if (load && byte) {
            return "ldrb";
        }
        if (load) {
            return "ldr";
        }
        if (byte) {
            return "strb";
        }
        return "str";
    }
    if ((word & 0x0E000000) == 0x08000000) {
        return (word & 0x00100000) != 0 ? "ldm" : "stm";
    }
    if ((word & 0x0C000000) == 0x00000000) {
        return "data-processing";
    }
    return "other";
}

std::uint32_t sign_extend_arm_branch_offset(std::uint32_t offset)
{
    constexpr std::uint32_t sign_bit = 1u << 25;
    constexpr std::uint32_t value_mask = (1u << 26) - 1;
    offset &= value_mask;
    if ((offset & sign_bit) == 0) {
        return offset;
    }
    return offset | ~value_mask;
}

void print_arm_branch_detail(const fe::BinaryReader& reader, std::size_t instruction_offset, std::uint32_t word)
{
    if ((word & 0x0E000000) != 0x0A000000) {
        return;
    }

    const auto raw_offset = (word & 0x00FFFFFF) << 2;
    const auto signed_offset = sign_extend_arm_branch_offset(raw_offset);
    const auto target = fe::gba::rom_address(instruction_offset) + 8 + signed_offset;

    std::cout << "  target=0x" << std::hex << std::uppercase << std::setw(8)
              << std::setfill('0') << target
              << " (" << classify_gba_address_value(target, reader.size()) << ")"
              << std::dec;
}

void print_arm_window(const fe::BinaryReader& reader, std::size_t offset, std::size_t word_count)
{
    if ((offset % 4) != 0) {
        throw std::runtime_error("ARM window offset must be 4-byte aligned");
    }

    std::cout << "offset: 0x" << std::hex << std::uppercase << std::setw(6)
              << std::setfill('0') << offset << std::dec << '\n';
    std::cout << "address: 0x" << std::hex << std::uppercase << std::setw(8)
              << fe::gba::rom_address(offset) << std::dec << '\n';

    for (std::size_t i = 0; i < word_count; ++i) {
        const auto current = offset + i * 4;
        if (current + 4 > reader.size()) {
            break;
        }

        const auto word = reader.read_u32_le(current);
        std::cout << "0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << current
                  << "  0x" << std::setw(8) << fe::gba::rom_address(current)
                  << "  0x" << std::setw(8) << word
                  << "  " << classify_arm_word(word);
        print_arm_branch_detail(reader, current, word);
        std::cout << std::dec << '\n';
    }
}

bool print_milestone1_report(
    const fe::gba::Rom& rom,
    const fe::BinaryReader& reader,
    const std::filesystem::path& derived_dir
)
{
    std::cout << "milestone: 1\n";
    std::cout << "status: complete\n";
    std::cout << "target: " << rom.target_id() << '\n';
    std::cout << "size: " << rom.size() << " bytes\n";
    std::cout << "fnv1a64: 0x" << std::hex << std::uppercase << std::setw(16)
              << std::setfill('0') << rom.fnv1a64() << std::dec << '\n';

    std::cout << "\n[known tables]\n";
    const bool known_ok = verify_known_tables(derived_dir, rom, reader);
    std::cout << "known tables status: " << (known_ok ? "ok" : "mismatch") << '\n';

    std::cout << "\n[pointer ranking]\n";
    const auto ranked_runs = make_ranked_pointer_runs(reader, 0, rom.size(), 8, 16, 32);
    std::cout << "coverage: 0x" << std::hex << std::uppercase << rom.size()
              << " / 0x" << rom.size() << std::dec << " (100%)\n";
    std::cout << "ranked runs: " << ranked_runs.size() << '\n';
    const auto top_count = std::min<std::size_t>(5, ranked_runs.size());
    for (std::size_t i = 0; i < top_count; ++i) {
        const auto& ranked = ranked_runs[i];
        std::cout << "  " << i + 1
                  << " offset=0x" << std::hex << std::uppercase << std::setw(6)
                  << std::setfill('0') << ranked.run.offset
                  << " address=0x" << std::setw(8) << fe::gba::rom_address(ranked.run.offset)
                  << std::dec << std::setfill(' ')
                  << " count=" << ranked.run.count
                  << " lz77_samples=" << ranked.lz77_candidate_samples
                  << " thumb_samples=" << ranked.likely_thumb_code_samples
                  << '\n';
    }

    std::cout << "\n[documented pointer ranges]\n";
    print_pointer_table_summary(reader, 0xBA2084, 102, 0);
    print_pointer_table_summary(reader, 0xBA2264, 99, 0);
    print_pointer_table_summary(reader, 0xBA49DC, 99, 0);
    print_pointer_table_summary(reader, 0xBA29D8, 88, 0);
    print_pointer_table_summary(reader, 0xBDB3D0, 69, 0);
    print_pointer_table_summary(reader, 0xB901B0, 256, 0);

    std::cout << "\n[structured range hypothesis]\n";
    print_pointer_struct_summary(reader, 0xC9C9CC, 49, 5, 0);

    std::cout << "\n[known graphics asset table]\n";
    print_asset_table(reader, 0xB91588, 4);

    std::cout << "\nresult: " << (known_ok ? "ok" : "mismatch") << '\n';
    return known_ok;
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

        if (command == "rank-pointer-runs") {
            if (argc != 9) {
                print_usage(argv[0]);
                return 2;
            }

            const auto start = parse_offset(argv[3], rom.size());
            const auto length = parse_u32(argv[4]);
            const auto min_run = parse_u32(argv[5]);
            const auto samples = parse_u32(argv[6]);
            const auto preview_bytes = parse_u32(argv[7]);
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }
            if (!min_run || *min_run == 0) {
                throw std::runtime_error("invalid min-run: " + std::string(argv[5]));
            }
            if (!samples || *samples == 0) {
                throw std::runtime_error("invalid samples: " + std::string(argv[6]));
            }
            if (!preview_bytes || *preview_bytes == 0) {
                throw std::runtime_error("invalid preview-bytes: " + std::string(argv[7]));
            }

            write_ranked_pointer_runs_json(
                argv[8],
                rom,
                reader,
                start,
                *length,
                *min_run,
                *samples,
                *preview_bytes
            );

            std::cout << "wrote ranked pointer runs to " << argv[8] << '\n';
            return 0;
        }

        if (command == "rank-pointer-runs-report") {
            if (argc != 9) {
                print_usage(argv[0]);
                return 2;
            }

            const auto start = parse_offset(argv[3], rom.size());
            const auto length = parse_u32(argv[4]);
            const auto min_run = parse_u32(argv[5]);
            const auto samples = parse_u32(argv[6]);
            const auto preview_bytes = parse_u32(argv[7]);
            const auto top_count = parse_u32(argv[8]);
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }
            if (!min_run || *min_run == 0) {
                throw std::runtime_error("invalid min-run: " + std::string(argv[5]));
            }
            if (!samples || *samples == 0) {
                throw std::runtime_error("invalid samples: " + std::string(argv[6]));
            }
            if (!preview_bytes || *preview_bytes == 0) {
                throw std::runtime_error("invalid preview-bytes: " + std::string(argv[7]));
            }
            if (!top_count || *top_count == 0) {
                throw std::runtime_error("invalid top-count: " + std::string(argv[8]));
            }

            print_ranked_pointer_runs_report(
                rom,
                reader,
                start,
                *length,
                *min_run,
                *samples,
                *preview_bytes,
                *top_count
            );
            return 0;
        }

        if (command == "u16-array") {
            if (argc != 7) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            const auto count = parse_u32(argv[4]);
            if (!count || *count == 0) {
                throw std::runtime_error("invalid count: " + std::string(argv[4]));
            }

            write_u16_array_json(argv[6], rom, reader, offset, *count, argv[5]);
            std::cout << "wrote u16 array to " << argv[6] << '\n';
            return 0;
        }

        if (command == "known-tables") {
            if (argc != 4) {
                print_usage(argv[0]);
                return 2;
            }

            write_known_tables(argv[3], rom, reader);
            std::cout << "wrote " << (sizeof(kKnownU16Arrays) / sizeof(kKnownU16Arrays[0]))
                      << " known tables and metadata to " << argv[3] << '\n';
            return 0;
        }

        if (command == "verify-known-tables") {
            if (argc != 4) {
                print_usage(argv[0]);
                return 2;
            }

            const bool ok = verify_known_tables(argv[3], rom, reader);
            std::cout << "result: " << (ok ? "ok" : "mismatch") << '\n';
            return ok ? 0 : 1;
        }

        if (command == "milestone1-report") {
            if (argc != 4) {
                print_usage(argv[0]);
                return 2;
            }

            const bool ok = print_milestone1_report(rom, reader, argv[3]);
            return ok ? 0 : 1;
        }

        if (command == "lz77-info") {
            if (argc != 4) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            print_lz77_info(reader, offset);
            return 0;
        }

        if (command == "lz77-summary") {
            if (argc != 4) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            print_lz77_summary(reader, offset);
            return 0;
        }

        if (command == "lz77-tile-summary") {
            if (argc != 4) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            print_lz77_tile_summary(reader, offset);
            return 0;
        }

        if (command == "scan-lz77") {
            if (argc != 6) {
                print_usage(argv[0]);
                return 2;
            }

            const auto start = parse_offset(argv[3], rom.size());
            const auto length = parse_u32(argv[4]);
            const auto min_decompressed_size = parse_u32(argv[5]);
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }
            if (!min_decompressed_size) {
                throw std::runtime_error("invalid min-decompressed-size: " + std::string(argv[5]));
            }

            scan_lz77(reader, start, *length, *min_decompressed_size);
            return 0;
        }

        if (command == "palette-summary") {
            if (argc != 5) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            const auto color_count = parse_u32(argv[4]);
            if (!color_count || *color_count == 0) {
                throw std::runtime_error("invalid color-count: " + std::string(argv[4]));
            }

            print_palette_summary(reader, offset, *color_count);
            return 0;
        }

        if (command == "scan-palettes") {
            if (argc != 8) {
                print_usage(argv[0]);
                return 2;
            }

            const auto start = parse_offset(argv[3], rom.size());
            const auto length = parse_u32(argv[4]);
            const auto color_count = parse_u32(argv[5]);
            const auto min_unique_colors = parse_u32(argv[6]);
            const auto require_zero_first = parse_u32(argv[7]);
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[4]));
            }
            if (!color_count || *color_count == 0) {
                throw std::runtime_error("invalid color-count: " + std::string(argv[5]));
            }
            if (!min_unique_colors) {
                throw std::runtime_error("invalid min-unique-colors: " + std::string(argv[6]));
            }
            if (!require_zero_first || *require_zero_first > 1) {
                throw std::runtime_error("invalid require-zero-first: " + std::string(argv[7]));
            }

            scan_palettes(
                reader,
                start,
                *length,
                *color_count,
                *min_unique_colors,
                *require_zero_first == 1
            );
            return 0;
        }

        if (command == "find-ptr") {
            if (argc != 7) {
                print_usage(argv[0]);
                return 2;
            }

            const auto target_pointer = parse_rom_pointer_value(argv[3], rom.size());
            const auto start = parse_offset(argv[4], rom.size());
            const auto length = parse_u32(argv[5]);
            const auto stride = parse_u32(argv[6]);
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[5]));
            }
            if (!stride || (*stride != 1 && *stride != 2 && *stride != 4)) {
                throw std::runtime_error("stride must be 1, 2, or 4");
            }

            std::cout << "target pointer: 0x" << std::hex << std::uppercase << std::setw(8)
                      << std::setfill('0') << target_pointer << std::dec << '\n';
            find_pointer_references(reader, target_pointer, start, *length, *stride);
            return 0;
        }

        if (command == "find-u32") {
            if (argc != 7) {
                print_usage(argv[0]);
                return 2;
            }

            const auto target_value = parse_u32(argv[3]);
            const auto start = parse_offset(argv[4], rom.size());
            const auto length = parse_u32(argv[5]);
            const auto stride = parse_u32(argv[6]);
            if (!target_value) {
                throw std::runtime_error("invalid value: " + std::string(argv[3]));
            }
            if (!length) {
                throw std::runtime_error("invalid length: " + std::string(argv[5]));
            }
            if (!stride || (*stride != 1 && *stride != 2 && *stride != 4)) {
                throw std::runtime_error("stride must be 1, 2, or 4");
            }

            std::cout << "target value: 0x" << std::hex << std::uppercase << std::setw(8)
                      << std::setfill('0') << *target_value
                      << " (" << classify_gba_address_value(*target_value, reader.size()) << ")"
                      << std::dec << '\n';
            find_u32_values(reader, *target_value, start, *length, *stride);
            return 0;
        }

        if (command == "asset-table") {
            if (argc != 5) {
                print_usage(argv[0]);
                return 2;
            }

            const auto table_offset = parse_offset(argv[3], rom.size());
            const auto entry_count = parse_u32(argv[4]);
            if (!entry_count || *entry_count == 0) {
                throw std::runtime_error("invalid entry-count: " + std::string(argv[4]));
            }

            print_asset_table(reader, table_offset, *entry_count);
            return 0;
        }

        if (command == "ptr-table-summary") {
            if (argc != 6) {
                print_usage(argv[0]);
                return 2;
            }

            const auto table_offset = parse_offset(argv[3], rom.size());
            const auto pointer_count = parse_u32(argv[4]);
            const auto preview_count = parse_u32(argv[5]);
            if (!pointer_count || *pointer_count == 0) {
                throw std::runtime_error("invalid pointer-count: " + std::string(argv[4]));
            }
            if (!preview_count) {
                throw std::runtime_error("invalid preview-count: " + std::string(argv[5]));
            }

            print_pointer_table_summary(reader, table_offset, *pointer_count, *preview_count);
            return 0;
        }

        if (command == "ptr-struct-summary") {
            if (argc != 7) {
                print_usage(argv[0]);
                return 2;
            }

            const auto table_offset = parse_offset(argv[3], rom.size());
            const auto entry_count = parse_u32(argv[4]);
            const auto pointers_per_entry = parse_u32(argv[5]);
            const auto preview_entries = parse_u32(argv[6]);
            if (!entry_count || *entry_count == 0) {
                throw std::runtime_error("invalid entry-count: " + std::string(argv[4]));
            }
            if (!pointers_per_entry || *pointers_per_entry == 0) {
                throw std::runtime_error("invalid pointers-per-entry: " + std::string(argv[5]));
            }
            if (!preview_entries) {
                throw std::runtime_error("invalid preview-entries: " + std::string(argv[6]));
            }

            print_pointer_struct_summary(
                reader,
                table_offset,
                *entry_count,
                *pointers_per_entry,
                *preview_entries
            );
            return 0;
        }

        if (command == "thumb-window") {
            if (argc != 5) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            const auto halfword_count = parse_u32(argv[4]);
            if (!halfword_count || *halfword_count == 0) {
                throw std::runtime_error("invalid halfword-count: " + std::string(argv[4]));
            }

            print_thumb_window(reader, offset, *halfword_count);
            return 0;
        }

        if (command == "arm-window") {
            if (argc != 5) {
                print_usage(argv[0]);
                return 2;
            }

            const auto offset = parse_offset(argv[3], rom.size());
            const auto word_count = parse_u32(argv[4]);
            if (!word_count || *word_count == 0) {
                throw std::runtime_error("invalid word-count: " + std::string(argv[4]));
            }

            print_arm_window(reader, offset, *word_count);
            return 0;
        }

        print_usage(argv[0]);
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
