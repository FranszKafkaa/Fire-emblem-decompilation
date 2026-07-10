#include "fe/app/rom_workflow.hpp"

#include "fe/binary_reader.hpp"
#include "fe/engine/metadata.hpp"
#include "fe/engine/numeric_table.hpp"
#include "fe/gba/pointer_scan.hpp"
#include "fe/gba/rom.hpp"

#include <cstdint>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fe::app {
namespace {

std::string hex_u64(std::uint64_t value)
{
    std::ostringstream output;
    output << "0x" << std::uppercase << std::hex << value;
    return output.str();
}

std::size_t parse_hex_size(const std::string& value)
{
    std::size_t parsed_chars = 0;
    const auto result = static_cast<std::size_t>(std::stoull(value, &parsed_chars, 16));
    if (parsed_chars != value.size()) {
        throw std::runtime_error("invalid hex value: " + value);
    }

    return result;
}

std::uint16_t read_u16_le(std::span<const std::uint8_t> bytes, std::size_t offset)
{
    if (offset + 1 >= bytes.size()) {
        throw std::runtime_error("u16 table read exceeds ROM size");
    }

    return static_cast<std::uint16_t>(bytes[offset])
        | static_cast<std::uint16_t>(bytes[offset + 1] << 8);
}

} // namespace

bool RomWorkflowResult::ok() const noexcept
{
    return target_ok && metadata_ok && trig_ok;
}

const char* issue_label(WorkflowIssue issue) noexcept
{
    switch (issue) {
    case WorkflowIssue::None:
        return "OK";
    case WorkflowIssue::RomIdentityMismatch:
        return "WRONG ROM";
    case WorkflowIssue::MissingDerivedData:
        return "MISSING DATA";
    case WorkflowIssue::MetadataMismatch:
        return "METADATA MISMATCH";
    case WorkflowIssue::FixtureMismatch:
        return "FIXTURE MISMATCH";
    case WorkflowIssue::VerificationMismatch:
        return "VERIFY MISMATCH";
    case WorkflowIssue::ReportMismatch:
        return "REPORT MISMATCH";
    case WorkflowIssue::ReadError:
        return "READ ERROR";
    }

    return "ERROR";
}

std::filesystem::path derived_dir_from_executable(const char* executable_path)
{
    const auto cwd_candidate = std::filesystem::current_path() / "data" / "derived";
    if (std::filesystem::exists(cwd_candidate)) {
        return cwd_candidate;
    }

    if (executable_path == nullptr || std::string(executable_path).empty()) {
        return cwd_candidate;
    }

    const auto executable = std::filesystem::absolute(executable_path);
    const auto build_relative = executable.parent_path().parent_path() / "data" / "derived";
    if (std::filesystem::exists(build_relative)) {
        return build_relative;
    }

    return cwd_candidate;
}

RomWorkflowResult load_rom_workflow(
    const std::filesystem::path& rom_path,
    const std::filesystem::path& derived_dir
)
{
    auto rom = fe::gba::Rom::load(rom_path);

    RomWorkflowResult result;
    result.rom_path = rom_path;
    result.target_id = rom.target_id();
    result.fnv1a64 = hex_u64(rom.fnv1a64());
    result.rom_size = rom.size();
    result.target_ok = rom.is_expected_target_rom();

    std::ostringstream message;
    if (result.target_ok) {
        fe::engine::ProjectMetadata metadata;
        fe::engine::QuarterTrigTables trig_tables;
        try {
            metadata = fe::engine::load_project_metadata(derived_dir / "known_metadata.json");
            trig_tables = fe::engine::load_quarter_trig_tables(derived_dir);
        } catch (const std::exception&) {
            result.issue = WorkflowIssue::MissingDerivedData;
            result.message = "Missing or unreadable promoted data in data/derived";
            return result;
        }

        result.metadata_ok = metadata.target_id == result.target_id
            && metadata.fnv1a64 == result.fnv1a64
            && metadata.find_known_table("engine_trig_sine_quarter_u12") != nullptr
            && metadata.find_known_table("engine_trig_cosine_quarter_u12") != nullptr;
        result.trig_ok = trig_tables.sine.target_id == result.target_id
            && trig_tables.cosine.target_id == result.target_id
            && trig_tables.sine.fnv1a64 == result.fnv1a64
            && trig_tables.cosine.fnv1a64 == result.fnv1a64
            && fe::engine::is_quarter_u12_trig_pair(trig_tables);
        result.known_table_count = metadata.known_tables.size();
        result.candidate_range_count = metadata.candidate_ranges.size();
        result.trig_table_count = result.trig_ok ? 2 : 0;

        if (result.ok()) {
            result.issue = WorkflowIssue::None;
            message << "ROM OK: " << result.target_id << ", metadata OK, engine fixtures OK";
        } else if (!result.metadata_ok) {
            result.issue = WorkflowIssue::MetadataMismatch;
            message << "ROM OK: " << result.target_id << ", metadata identity mismatch";
        } else {
            result.issue = WorkflowIssue::FixtureMismatch;
            message << "ROM OK: " << result.target_id << ", engine fixture mismatch";
        }
    } else {
        result.issue = WorkflowIssue::RomIdentityMismatch;
        message << "Wrong ROM: " << result.target_id << " is not AE7E01 Rev.0";
    }

    result.message = message.str();
    return result;
}

PromotedDataVerification verify_promoted_data(
    const std::filesystem::path& rom_path,
    const std::filesystem::path& derived_dir
)
{
    auto rom = fe::gba::Rom::load(rom_path);

    PromotedDataVerification result;
    result.rom_path = rom_path;
    result.target_id = rom.target_id();
    result.fnv1a64 = hex_u64(rom.fnv1a64());
    result.target_ok = rom.is_expected_target_rom();

    fe::engine::ProjectMetadata metadata;
    try {
        metadata = fe::engine::load_project_metadata(derived_dir / "known_metadata.json");
    } catch (const std::exception&) {
        result.issue = WorkflowIssue::MissingDerivedData;
        result.message = "Verification failed: missing promoted metadata";
        return result;
    }

    result.metadata_ok = metadata.target_id == result.target_id
        && metadata.fnv1a64 == result.fnv1a64;

    if (!result.target_ok) {
        result.ok = false;
        result.issue = WorkflowIssue::RomIdentityMismatch;
        result.message = "Verification failed: wrong ROM";
        return result;
    }
    if (!result.metadata_ok) {
        result.ok = false;
        result.issue = WorkflowIssue::MetadataMismatch;
        result.message = "Verification failed: metadata identity mismatch";
        return result;
    }

    for (const auto& table : metadata.known_tables) {
        if (table.type != "u16_le") {
            continue;
        }

        fe::engine::U16TableFixture fixture;
        try {
            fixture = fe::engine::load_u16_table_fixture(derived_dir / table.file);
        } catch (const std::exception&) {
            result.issue = WorkflowIssue::MissingDerivedData;
            result.message = "Verification failed: missing promoted table fixture";
            return result;
        }
        const auto table_offset = parse_hex_size(table.offset);

        ++result.checked_tables;
        for (std::size_t index = 0; index < fixture.values.size(); ++index) {
            const auto rom_value = read_u16_le(rom.bytes(), table_offset + index * sizeof(std::uint16_t));
            if (rom_value != fixture.values[index]) {
                ++result.mismatches;
            }
            ++result.checked_values;
        }
    }

    result.ok = result.checked_tables == metadata.known_tables.size()
        && result.checked_tables != 0
        && result.mismatches == 0;

    std::ostringstream message;
    if (result.ok) {
        result.issue = WorkflowIssue::None;
        message << "Verification OK: " << result.checked_tables
                << " tables, " << result.checked_values << " values";
    } else {
        result.issue = WorkflowIssue::VerificationMismatch;
        message << "Verification failed: " << result.mismatches
                << " mismatches across " << result.checked_tables << " tables";
    }
    result.message = message.str();
    return result;
}

SafeReportSummary build_safe_report_summary(
    const std::filesystem::path& rom_path,
    const std::filesystem::path& derived_dir
)
{
    auto rom = fe::gba::Rom::load(rom_path);
    const fe::BinaryReader reader(rom.bytes());
    const auto verification = verify_promoted_data(rom_path, derived_dir);
    fe::engine::ProjectMetadata metadata;
    try {
        metadata = fe::engine::load_project_metadata(derived_dir / "known_metadata.json");
    } catch (const std::exception&) {
        SafeReportSummary report;
        report.rom_path = rom_path;
        report.target_id = rom.target_id();
        report.fnv1a64 = hex_u64(rom.fnv1a64());
        report.rom_size = rom.size();
        report.target_ok = rom.is_expected_target_rom();
        report.issue = WorkflowIssue::MissingDerivedData;
        report.message = "Report failed: missing promoted metadata";
        return report;
    }
    const auto pointer_runs = fe::gba::scan_pointer_runs(reader, 0, rom.size(), 8);

    SafeReportSummary report;
    report.rom_path = rom_path;
    report.target_id = rom.target_id();
    report.fnv1a64 = hex_u64(rom.fnv1a64());
    report.rom_size = rom.size();
    report.coverage_bytes = rom.size();
    report.pointer_run_count = pointer_runs.size();
    report.known_table_count = metadata.known_tables.size();
    report.candidate_range_count = metadata.candidate_ranges.size();
    report.fixture_value_count = verification.checked_values;
    report.target_ok = rom.is_expected_target_rom();
    report.promoted_data_ok = verification.ok;
    report.ok = report.target_ok && report.promoted_data_ok && report.coverage_bytes == report.rom_size;

    std::ostringstream message;
    if (report.ok) {
        report.issue = WorkflowIssue::None;
        message << "Report OK: " << report.pointer_run_count
                << " pointer runs, 100% scan coverage";
    } else {
        report.issue = verification.issue == WorkflowIssue::None
            ? WorkflowIssue::ReportMismatch
            : verification.issue;
        message << "Report failed: target or promoted data mismatch";
    }
    report.message = message.str();
    return report;
}

} // namespace fe::app
