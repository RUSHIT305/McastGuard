#pragma once

#include "mcastguard/packet.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mcastguard {

class ReorderEngine {
public:
    static constexpr std::size_t WINDOW_SIZE = 64;

    enum class Result {
        Accepted,
        Buffered,
        Duplicate,
        TooOld,
        WindowExceeded
    };

    using EmitCallback = void (*)(const Packet&, void*) noexcept;

    struct Statistics {
        std::uint64_t packets_received{};
        std::uint64_t packets_emitted{};
        std::uint64_t duplicates{};
        std::uint64_t gaps_detected{};
        std::uint64_t packets_too_old{};
        std::uint64_t window_overflows{};
    };

    explicit ReorderEngine(std::uint64_t initial_sequence);

    Result process(
        const Packet& packet,
        EmitCallback emit,
        void* context = nullptr
    );

    [[nodiscard]] std::uint64_t next_expected() const noexcept;
    [[nodiscard]] std::uint64_t received_bitmap() const noexcept;
    [[nodiscard]] const Statistics& statistics() const noexcept;

private:
    struct Slot {
        Packet packet{};
        bool occupied{false};
    };

    std::array<Slot, WINDOW_SIZE> window_{};

    std::uint64_t next_expected_{};
    std::uint64_t received_bitmap_{};
    Statistics statistics_{};

    void emit_ready_packets(
        EmitCallback emit,
        void* context
    ) noexcept;
};

} // namespace mcastguard
