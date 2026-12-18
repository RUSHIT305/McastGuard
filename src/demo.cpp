#include "mcastguard/feed_arbiter.hpp"

#include <iostream>

namespace {

void emit_packet(
    const mcastguard::Packet& packet,
    void*
) noexcept {
    std::cout << "  EMIT: " << packet.sequence_number << '\n';
}

const char* result_name(mcastguard::FeedArbiter::Result result) {
    using Result = mcastguard::FeedArbiter::Result;

    switch (result) {
        case Result::Accepted:           return "ACCEPTED";
        case Result::Buffered:           return "BUFFERED";
        case Result::DuplicateSuppressed:return "DUPLICATE SUPPRESSED";
        case Result::TooOld:             return "TOO OLD";
        case Result::WindowExceeded:     return "WINDOW EXCEEDED";
    }

    return "UNKNOWN";
}

void submit(
    mcastguard::FeedArbiter& arbiter,
    mcastguard::Feed feed,
    std::uint64_t sequence
) {
    const char* feed_name =
        feed == mcastguard::Feed::A ? "A" : "B";

    std::cout << "Feed " << feed_name
              << ": Packet " << sequence << '\n';

    const mcastguard::Packet packet{
        sequence,
        sequence * 100,
        static_cast<std::int64_t>(sequence),
        feed
    };

    const auto result = arbiter.process(
        packet,
        emit_packet
    );

    std::cout << "  RESULT: " << result_name(result) << "\n\n";
}

} // namespace

int main() {
    using mcastguard::Feed;
    using mcastguard::FeedArbiter;

    std::cout << "====================================\n";
    std::cout << "       McastGuard CLI Demo\n";
    std::cout << "====================================\n\n";

    std::cout << "Scenario: out-of-order delivery and "
                 "redundant A/B feeds\n\n";

    FeedArbiter arbiter{100};

    submit(arbiter, Feed::A, 100);
    submit(arbiter, Feed::A, 102);
    submit(arbiter, Feed::B, 102);
    submit(arbiter, Feed::B, 101);

    const auto& stats = arbiter.statistics();

    std::cout << "====================================\n";
    std::cout << "              SUMMARY\n";
    std::cout << "====================================\n";
    std::cout << "Feed A packets:       "
              << stats.feed_a_packets << '\n';
    std::cout << "Feed B packets:       "
              << stats.feed_b_packets << '\n';
    std::cout << "Duplicates suppressed:"
              << ' ' << stats.duplicates_suppressed << '\n';
    std::cout << "Expected emitted order: 100, 101, 102\n";

    return 0;
}
