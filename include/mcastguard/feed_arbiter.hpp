#pragma once

#include "mcastguard/reorder_engine.hpp"

#include <array>
#include <cstdint>

namespace mcastguard {

class FeedArbiter {
public:
    enum class Result {
        Accepted,
        Buffered,
        DuplicateSuppressed,
        TooOld,
        WindowExceeded
    };

    struct Statistics {
        std::uint64_t feed_a_packets{};
        std::uint64_t feed_b_packets{};
        std::uint64_t duplicates_suppressed{};
    };

    explicit FeedArbiter(std::uint64_t initial_sequence);

    Result process(
        const Packet& packet,
        ReorderEngine::EmitCallback emit,
        void* context = nullptr
    );

    [[nodiscard]] const Statistics& statistics() const noexcept;

private:
    struct SeenEntry {
        std::uint64_t sequence_number{};
        bool valid{false};
    };

    ReorderEngine reorder_engine_;
    std::array<SeenEntry, ReorderEngine::WINDOW_SIZE> seen_{};
    Statistics statistics_{};
};

} // namespace mcastguard
