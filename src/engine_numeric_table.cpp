#include "fe/engine/numeric_table.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <regex>
#include <stdexcept>
#include <string>
#include <string_view>

namespace fe::engine {
namespace {

std::string read_text_file(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open numeric table fixture: " + path.string());
    }

    return {
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    };
}

std::string require_string_field(std::string_view object, std::string_view name)
{
    const std::regex pattern("\"" + std::string(name) + "\"\\s*:\\s*\"([^\"]*)\"");
    std::cmatch match;
    if (!std::regex_search(object.data(), object.data() + object.size(), match, pattern)) {
        throw std::runtime_error("missing numeric table string field: " + std::string(name));
    }

    return match[1].str();
}

std::size_t require_size_field(std::string_view object, std::string_view name)
{
    const std::regex pattern("\"" + std::string(name) + "\"\\s*:\\s*([0-9]+)");
    std::cmatch match;
    if (!std::regex_search(object.data(), object.data() + object.size(), match, pattern)) {
        throw std::runtime_error("missing numeric table numeric field: " + std::string(name));
    }

    return static_cast<std::size_t>(std::stoull(match[1].str()));
}

std::string_view require_object_body(std::string_view json, std::string_view name)
{
    const auto key = "\"" + std::string(name) + "\"";
    const auto key_pos = json.find(key);
    if (key_pos == std::string_view::npos) {
        throw std::runtime_error("missing numeric table object: " + std::string(name));
    }

    const auto open = json.find('{', key_pos);
    if (open == std::string_view::npos) {
        throw std::runtime_error("missing numeric table object open: " + std::string(name));
    }

    int depth = 0;
    for (std::size_t pos = open; pos < json.size(); ++pos) {
        if (json[pos] == '{') {
            ++depth;
        } else if (json[pos] == '}') {
            --depth;
            if (depth == 0) {
                return json.substr(open + 1, pos - open - 1);
            }
        }
    }

    throw std::runtime_error("unterminated numeric table object: " + std::string(name));
}

std::string_view require_array_body(std::string_view json, std::string_view name)
{
    const auto key = "\"" + std::string(name) + "\"";
    const auto key_pos = json.find(key);
    if (key_pos == std::string_view::npos) {
        throw std::runtime_error("missing numeric table array: " + std::string(name));
    }

    const auto open = json.find('[', key_pos);
    if (open == std::string_view::npos) {
        throw std::runtime_error("missing numeric table array open: " + std::string(name));
    }

    int depth = 0;
    for (std::size_t pos = open; pos < json.size(); ++pos) {
        if (json[pos] == '[') {
            ++depth;
        } else if (json[pos] == ']') {
            --depth;
            if (depth == 0) {
                return json.substr(open + 1, pos - open - 1);
            }
        }
    }

    throw std::runtime_error("unterminated numeric table array: " + std::string(name));
}

std::vector<std::string_view> object_views(std::string_view array_body)
{
    std::vector<std::string_view> objects;
    int depth = 0;
    std::size_t object_start = std::string_view::npos;

    for (std::size_t pos = 0; pos < array_body.size(); ++pos) {
        if (array_body[pos] == '{') {
            if (depth == 0) {
                object_start = pos;
            }
            ++depth;
        } else if (array_body[pos] == '}') {
            --depth;
            if (depth == 0 && object_start != std::string_view::npos) {
                objects.push_back(array_body.substr(object_start, pos - object_start + 1));
                object_start = std::string_view::npos;
            }
        }
    }

    return objects;
}

} // namespace

std::size_t U16TableFixture::count() const noexcept
{
    return values.size();
}

U16TableFixture parse_u16_table_fixture(std::string_view json)
{
    U16TableFixture fixture;

    const auto rom = require_object_body(json, "rom");
    fixture.target_id = require_string_field(rom, "target_id");
    fixture.fnv1a64 = require_string_field(rom, "fnv1a64");

    const auto array = require_object_body(json, "array");
    fixture.name = require_string_field(array, "name");
    fixture.type = require_string_field(array, "type");
    fixture.offset = require_string_field(array, "offset");
    fixture.address = require_string_field(array, "address");
    const auto expected_count = require_size_field(array, "count");
    fixture.byte_length = require_size_field(array, "byte_length");

    if (fixture.type != "u16_le") {
        throw std::runtime_error("unsupported numeric table type: " + fixture.type);
    }
    if (fixture.byte_length != expected_count * sizeof(std::uint16_t)) {
        throw std::runtime_error("numeric table byte_length does not match u16 count");
    }

    std::size_t expected_index = 0;
    for (const auto object : object_views(require_array_body(json, "values"))) {
        const auto index = require_size_field(object, "index");
        const auto value = require_size_field(object, "value");
        if (index != expected_index) {
            throw std::runtime_error("numeric table values are not contiguous");
        }
        if (value > 0xFFFF) {
            throw std::runtime_error("numeric table value is outside u16 range");
        }

        fixture.values.push_back(static_cast<std::uint16_t>(value));
        ++expected_index;
    }

    if (fixture.values.size() != expected_count) {
        throw std::runtime_error("numeric table value count does not match metadata count");
    }

    return fixture;
}

U16TableFixture load_u16_table_fixture(const std::filesystem::path& path)
{
    return parse_u16_table_fixture(read_text_file(path));
}

QuarterTrigTables load_quarter_trig_tables(const std::filesystem::path& derived_dir)
{
    return QuarterTrigTables{
        .sine = load_u16_table_fixture(derived_dir / "engine_trig_sine_quarter_u12.json"),
        .cosine = load_u16_table_fixture(derived_dir / "engine_trig_cosine_quarter_u12.json"),
    };
}

bool is_quarter_u12_trig_pair(const QuarterTrigTables& tables) noexcept
{
    if (tables.sine.name != "engine_trig_sine_quarter_u12"
        || tables.cosine.name != "engine_trig_cosine_quarter_u12"
        || tables.sine.type != "u16_le"
        || tables.cosine.type != "u16_le"
        || tables.sine.values.size() != 64
        || tables.cosine.values.size() != 64
        || tables.sine.values.front() != 0
        || tables.cosine.values.front() != 4096
        || tables.sine.values.back() != 4094
        || tables.cosine.values.back() != 100) {
        return false;
    }

    return std::is_sorted(tables.sine.values.begin(), tables.sine.values.end())
        && std::is_sorted(tables.cosine.values.rbegin(), tables.cosine.values.rend());
}

} // namespace fe::engine
