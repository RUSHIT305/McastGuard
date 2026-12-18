#pragma once

#include <cstdint>

namespace mcastguard {

enum class Feed : std::uint8_t {
    A,
    B
};

struct Packet {
    std::uint64_t sequence_number{};
    std::uint64_t timestamp{};
    std::int64_t payload{};
    Feed feed{Feed::A};
};

} // namespace mcastguard
