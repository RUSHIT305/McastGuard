#include "mcastguard/feed_arbiter.hpp"

namespace mcastguard {

FeedArbiter::FeedArbiter(std::uint64_t initial_sequence)
    : reorder_engine_(initial_sequence) {
}

FeedArbiter::Result FeedArbiter::process(
    const Packet& packet,
    ReorderEngine::EmitCallback emit,
    void* context
) {
    if (packet.feed == Feed::A) {
        ++statistics_.feed_a_packets;
    } else {
        ++statistics_.feed_b_packets;
    }

    const std::size_t index =
        static_cast<std::size_t>(
            packet.sequence_number % ReorderEngine::WINDOW_SIZE
        );

    const SeenEntry& entry = seen_[index];

    if (entry.valid &&
        entry.sequence_number == packet.sequence_number) {
        ++statistics_.duplicates_suppressed;
        return Result::DuplicateSuppressed;
    }

    const ReorderEngine::Result result =
        reorder_engine_.process(packet, emit, context);

    switch (result) {
        case ReorderEngine::Result::Accepted:
            seen_[index] = {packet.sequence_number, true};
            return Result::Accepted;

        case ReorderEngine::Result::Buffered:
            seen_[index] = {packet.sequence_number, true};
            return Result::Buffered;

        case ReorderEngine::Result::Duplicate:
            ++statistics_.duplicates_suppressed;
            return Result::DuplicateSuppressed;

        case ReorderEngine::Result::TooOld:
            return Result::TooOld;

        case ReorderEngine::Result::WindowExceeded:
            return Result::WindowExceeded;
    }

    return Result::TooOld;
}

const FeedArbiter::Statistics&
FeedArbiter::statistics() const noexcept {
    return statistics_;
}

} // namespace mcastguard
