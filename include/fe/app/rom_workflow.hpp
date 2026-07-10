#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

namespace fe::app {

enum class WorkflowIssue {
    None,
    RomIdentityMismatch,
    MissingDerivedData,
    MetadataMismatch,
    FixtureMismatch,
    VerificationMismatch,
    ReportMismatch,
    ReadError,
};

[[nodiscard]] const char* issue_label(WorkflowIssue issue) noexcept;

struct RomWorkflowResult {
    std::filesystem::path rom_path;
    std::string target_id;
    std::string fnv1a64;
    std::size_t rom_size{};
    std::size_t known_table_count{};
    std::size_t candidate_range_count{};
    std::size_t trig_table_count{};
    bool target_ok{};
    bool metadata_ok{};
    bool trig_ok{};
    WorkflowIssue issue{WorkflowIssue::None};
    std::string message = "Drop a Fire Emblem GBA ROM into this window";

    [[nodiscard]] bool ok() const noexcept;
};

struct PromotedDataVerification {
    std::filesystem::path rom_path;
    std::string target_id;
    std::string fnv1a64;
    std::size_t checked_tables{};
    std::size_t checked_values{};
    std::size_t mismatches{};
    bool target_ok{};
    bool metadata_ok{};
    bool ok{};
    WorkflowIssue issue{WorkflowIssue::None};
    std::string message = "Verification has not run";
};

struct SafeReportSummary {
    std::filesystem::path rom_path;
    std::string target_id;
    std::string fnv1a64;
    std::size_t rom_size{};
    std::size_t coverage_bytes{};
    std::size_t pointer_run_count{};
    std::size_t known_table_count{};
    std::size_t candidate_range_count{};
    std::size_t fixture_value_count{};
    bool target_ok{};
    bool promoted_data_ok{};
    bool ok{};
    WorkflowIssue issue{WorkflowIssue::None};
    std::string message = "Report has not run";
};

[[nodiscard]] std::filesystem::path derived_dir_from_executable(const char* executable_path);
[[nodiscard]] RomWorkflowResult load_rom_workflow(
    const std::filesystem::path& rom_path,
    const std::filesystem::path& derived_dir
);
[[nodiscard]] PromotedDataVerification verify_promoted_data(
    const std::filesystem::path& rom_path,
    const std::filesystem::path& derived_dir
);
[[nodiscard]] SafeReportSummary build_safe_report_summary(
    const std::filesystem::path& rom_path,
    const std::filesystem::path& derived_dir
);

} // namespace fe::app
