#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace fe::engine {

struct U16TableFixture {
    std::string target_id;
    std::string fnv1a64;
    std::string name;
    std::string type;
    std::string offset;
    std::string address;
    std::size_t byte_length{};
    std::vector<std::uint16_t> values;

    [[nodiscard]] std::size_t count() const noexcept;
};

struct QuarterTrigTables {
    U16TableFixture sine;
    U16TableFixture cosine;
};

[[nodiscard]] U16TableFixture parse_u16_table_fixture(std::string_view json);
[[nodiscard]] U16TableFixture load_u16_table_fixture(const std::filesystem::path& path);
[[nodiscard]] QuarterTrigTables load_quarter_trig_tables(const std::filesystem::path& derived_dir);
[[nodiscard]] bool is_quarter_u12_trig_pair(const QuarterTrigTables& tables) noexcept;

} // namespace fe::engine
