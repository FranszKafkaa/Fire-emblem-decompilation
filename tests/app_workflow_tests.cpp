#include "fe/app/rom_workflow.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string_view>

namespace {

int failures = 0;

void expect_eq(std::string_view name, int actual, int expected)
{
    if (actual == expected) {
        return;
    }

    std::cerr << "FAIL " << name << ": expected " << expected << ", got " << actual << '\n';
    ++failures;
}

void test_promoted_rom_workflow_loads()
{
    const std::filesystem::path rom_path = "Fire Emblem (USA, Australia).gba";
    if (!std::filesystem::exists(rom_path)) {
        std::cout << "app workflow tests skipped: local ROM not present\n";
        return;
    }

    const auto result = fe::app::load_rom_workflow(rom_path, "data/derived");

    expect_eq("workflow ok", result.ok() ? 1 : 0, 1);
    expect_eq("workflow target", result.target_id == "AE7E01 Rev.0" ? 1 : 0, 1);
    expect_eq("workflow hash", result.fnv1a64 == "0xF1194373E24C9BF0" ? 1 : 0, 1);
    expect_eq("workflow size", static_cast<int>(result.rom_size), 16777216);
    expect_eq("workflow known tables", static_cast<int>(result.known_table_count), 2);
    expect_eq("workflow candidate ranges", static_cast<int>(result.candidate_range_count), 8);
    expect_eq("workflow fixtures", static_cast<int>(result.trig_table_count), 2);
}

void test_promoted_data_verification()
{
    const std::filesystem::path rom_path = "Fire Emblem (USA, Australia).gba";
    if (!std::filesystem::exists(rom_path)) {
        std::cout << "app verification tests skipped: local ROM not present\n";
        return;
    }

    const auto result = fe::app::verify_promoted_data(rom_path, "data/derived");

    expect_eq("verification ok", result.ok ? 1 : 0, 1);
    expect_eq("verification target", result.target_ok ? 1 : 0, 1);
    expect_eq("verification metadata", result.metadata_ok ? 1 : 0, 1);
    expect_eq("verification tables", static_cast<int>(result.checked_tables), 2);
    expect_eq("verification values", static_cast<int>(result.checked_values), 128);
    expect_eq("verification mismatches", static_cast<int>(result.mismatches), 0);
}

void test_safe_report_summary()
{
    const std::filesystem::path rom_path = "Fire Emblem (USA, Australia).gba";
    if (!std::filesystem::exists(rom_path)) {
        std::cout << "app report tests skipped: local ROM not present\n";
        return;
    }

    const auto result = fe::app::build_safe_report_summary(rom_path, "data/derived");

    expect_eq("report ok", result.ok ? 1 : 0, 1);
    expect_eq("report coverage", static_cast<int>(result.coverage_bytes), 16777216);
    expect_eq("report pointer runs", static_cast<int>(result.pointer_run_count), 592);
    expect_eq("report known tables", static_cast<int>(result.known_table_count), 2);
    expect_eq("report candidates", static_cast<int>(result.candidate_range_count), 8);
    expect_eq("report fixture values", static_cast<int>(result.fixture_value_count), 128);
}

void test_missing_derived_data_is_classified()
{
    const std::filesystem::path rom_path = "Fire Emblem (USA, Australia).gba";
    if (!std::filesystem::exists(rom_path)) {
        std::cout << "app missing-data tests skipped: local ROM not present\n";
        return;
    }

    const auto result = fe::app::load_rom_workflow(rom_path, "data/not-present");
    expect_eq("missing data not ok", result.ok() ? 1 : 0, 0);
    expect_eq(
        "missing data issue",
        result.issue == fe::app::WorkflowIssue::MissingDerivedData ? 1 : 0,
        1
    );

    const auto verification = fe::app::verify_promoted_data(rom_path, "data/not-present");
    expect_eq("missing data verification issue", verification.issue == fe::app::WorkflowIssue::MissingDerivedData ? 1 : 0, 1);
}

} // namespace

int main()
{
    test_promoted_rom_workflow_loads();
    test_promoted_data_verification();
    test_safe_report_summary();
    test_missing_derived_data_is_classified();

    if (failures != 0) {
        std::cerr << failures << " app workflow test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "app workflow tests passed\n";
    return EXIT_SUCCESS;
}
