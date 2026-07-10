#include "fe/engine/metadata.hpp"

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
        throw std::runtime_error("failed to open metadata file: " + path.string());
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
        throw std::runtime_error("missing metadata string field: " + std::string(name));
    }

    return match[1].str();
}

std::size_t require_size_field(std::string_view object, std::string_view name)
{
    const std::regex pattern("\"" + std::string(name) + "\"\\s*:\\s*([0-9]+)");
    std::cmatch match;
    if (!std::regex_search(object.data(), object.data() + object.size(), match, pattern)) {
        throw std::runtime_error("missing metadata numeric field: " + std::string(name));
    }

    return static_cast<std::size_t>(std::stoull(match[1].str()));
}

std::optional<std::size_t> optional_size_field(std::string_view object, std::string_view name)
{
    const std::regex pattern("\"" + std::string(name) + "\"\\s*:\\s*([0-9]+)");
    std::cmatch match;
    if (!std::regex_search(object.data(), object.data() + object.size(), match, pattern)) {
        return std::nullopt;
    }

    return static_cast<std::size_t>(std::stoull(match[1].str()));
}

std::string_view require_array_body(std::string_view json, std::string_view name)
{
    const auto key = "\"" + std::string(name) + "\"";
    const auto key_pos = json.find(key);
    if (key_pos == std::string_view::npos) {
        throw std::runtime_error("missing metadata array: " + std::string(name));
    }

    const auto open = json.find('[', key_pos);
    if (open == std::string_view::npos) {
        throw std::runtime_error("missing metadata array open: " + std::string(name));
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

    throw std::runtime_error("unterminated metadata array: " + std::string(name));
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

const KnownTableMetadata* ProjectMetadata::find_known_table(std::string_view name) const noexcept
{
    for (const auto& table : known_tables) {
        if (table.name == name) {
            return &table;
        }
    }

    return nullptr;
}

const CandidateRangeMetadata* ProjectMetadata::find_candidate_range(std::string_view name) const noexcept
{
    for (const auto& range : candidate_ranges) {
        if (range.name == name) {
            return &range;
        }
    }

    return nullptr;
}

ProjectMetadata parse_project_metadata(std::string_view json)
{
    ProjectMetadata metadata;
    metadata.target_id = require_string_field(json, "target_id");
    metadata.fnv1a64 = require_string_field(json, "fnv1a64");

    for (const auto object : object_views(require_array_body(json, "known_tables"))) {
        KnownTableMetadata table;
        table.name = require_string_field(object, "name");
        table.offset = require_string_field(object, "offset");
        table.address = require_string_field(object, "address");
        table.type = require_string_field(object, "type");
        table.count = require_size_field(object, "count");
        table.file = require_string_field(object, "file");
        metadata.known_tables.push_back(table);
    }

    for (const auto object : object_views(require_array_body(json, "candidate_ranges"))) {
        CandidateRangeMetadata range;
        range.name = require_string_field(object, "name");
        range.offset = require_string_field(object, "offset");
        range.address = require_string_field(object, "address");
        range.pointer_count = optional_size_field(object, "pointer_count");
        range.entry_count = optional_size_field(object, "entry_count");
        range.classification = require_string_field(object, "classification");
        metadata.candidate_ranges.push_back(range);
    }

    return metadata;
}

ProjectMetadata load_project_metadata(const std::filesystem::path& path)
{
    return parse_project_metadata(read_text_file(path));
}

} // namespace fe::engine
