#include "fe/gba/pointer_scan.hpp"

#include "fe/gba/address.hpp"

#include <algorithm>

namespace fe::gba {

bool is_valid_rom_pointer(const fe::BinaryReader& reader, std::uint32_t value)
{
    const auto target = rom_offset(value);
    return target && *target < reader.size();
}

std::vector<PointerRun> scan_pointer_runs(
    const fe::BinaryReader& reader,
    std::size_t offset,
    std::size_t length,
    std::size_t min_run
)
{
    std::vector<PointerRun> runs;
    const auto end = std::min(reader.size(), offset + length);
    std::size_t run_start = 0;
    std::size_t run_count = 0;

    auto flush_run = [&]() {
        if (run_count >= min_run) {
            runs.push_back(PointerRun{run_start, run_count});
        }
        run_count = 0;
    };

    for (std::size_t current = offset; current + 4 <= end; current += 4) {
        if (is_valid_rom_pointer(reader, reader.read_u32_le(current))) {
            if (run_count == 0) {
                run_start = current;
            }
            ++run_count;
        } else {
            flush_run();
        }
    }

    flush_run();
    return runs;
}

} // namespace fe::gba

