#include "mcastguard/reorder_engine.hpp"

namespace mcastguard {

ReorderEngine::ReorderEngine(std::uint64_t initial_sequence)
    : next_expected_(initial_sequence) {
}

ReorderEngine::Result ReorderEngine::process(
    const Packet& packet,
    EmitCallback emit,
    void* context
) {
    ++statistics_.packets_received;

    if (packet.sequence_number < next_expected_) {
        ++statistics_.packets_too_old;
        return Result::TooOld;
    }

    const std::uint64_t distance =
        packet.sequence_number - next_expected_;

    if (distance >= WINDOW_SIZE) {
        ++statistics_.window_overflows;
        return Result::WindowExceeded;
    }

    const std::uint64_t bit = std::uint64_t{1} << distance;

    if ((received_bitmap_ & bit) != 0) {
        ++statistics_.duplicates;
        return Result::Duplicate;
    }

    if (distance > 0) {
        if (received_bitmap_ == 0) {
            ++statistics_.gaps_detected;
        }

        const std::size_t index =
            static_cast<std::size_t>(
                packet.sequence_number % WINDOW_SIZE
            );

        window_[index].packet = packet;
        window_[index].occupied = true;
        received_bitmap_ |= bit;

        return Result::Buffered;
    }

    // The expected packet has arrived. Emit it immediately.
    emit(packet, context);
    ++statistics_.packets_emitted;
    ++next_expected_;

    // Advance the bitmap so bit zero represents the new
    // expected sequence number.
    received_bitmap_ >>= 1;

    // Release any packets that are now contiguous.
    emit_ready_packets(emit, context);

    return Result::Accepted;
}

void ReorderEngine::emit_ready_packets(
    EmitCallback emit,
    void* context
) noexcept {
    while ((received_bitmap_ & 1U) != 0) {
        const std::size_t index =
            static_cast<std::size_t>(
                next_expected_ % WINDOW_SIZE
            );

        Slot& slot = window_[index];

        if (!slot.occupied) {
            break;
        }

        emit(slot.packet, context);

        slot.occupied = false;
        ++statistics_.packets_emitted;
        ++next_expected_;

        received_bitmap_ >>= 1;
    }
}

std::uint64_t ReorderEngine::next_expected() const noexcept {
    return next_expected_;
}

std::uint64_t ReorderEngine::received_bitmap() const noexcept {
    return received_bitmap_;
}

const ReorderEngine::Statistics&
ReorderEngine::statistics() const noexcept {
    return statistics_;
}

} // namespace mcastguard
