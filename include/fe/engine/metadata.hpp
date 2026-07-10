#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fe::engine {

struct KnownTableMetadata {
    std::string name;
    std::string offset;
    std::string address;
    std::string type;
    std::size_t count{};
    std::string file;
};

struct CandidateRangeMetadata {
    std::string name;
    std::string offset;
    std::string address;
    std::optional<std::size_t> pointer_count;
    std::optional<std::size_t> entry_count;
    std::string classification;
};

struct ProjectMetadata {
    std::string target_id;
    std::string fnv1a64;
    std::vector<KnownTableMetadata> known_tables;
    std::vector<CandidateRangeMetadata> candidate_ranges;

    [[nodiscard]] const KnownTableMetadata* find_known_table(std::string_view name) const noexcept;
    [[nodiscard]] const CandidateRangeMetadata* find_candidate_range(std::string_view name) const noexcept;
};

[[nodiscard]] ProjectMetadata parse_project_metadata(std::string_view json);
[[nodiscard]] ProjectMetadata load_project_metadata(const std::filesystem::path& path);

} // namespace fe::engine
