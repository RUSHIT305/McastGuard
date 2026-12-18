#include "mcastguard/feed_arbiter.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

using namespace mcastguard;

namespace {

struct Capture {
    std::vector<std::uint64_t> sequences;
};

void capture_packet(const Packet& packet, void* context) noexcept {
    auto* output = static_cast<Capture*>(context);
    output->sequences.push_back(packet.sequence_number);
}

int failures = 0;

void check(bool condition, const char* description) {
    if (condition) {
        std::cout << "[PASS] " << description << '\n';
    } else {
        std::cout << "[FAIL] " << description << '\n';
        ++failures;
    }
}

Packet make_packet(std::uint64_t sequence, Feed feed = Feed::A) {
    return Packet{sequence, sequence * 100, 42, feed};
}

void test_in_order_delivery() {
    ReorderEngine engine(100);
    Capture output;

    const auto first = engine.process(make_packet(100), capture_packet, &output);
    const auto second = engine.process(make_packet(101), capture_packet, &output);

    check(first == ReorderEngine::Result::Accepted &&
          second == ReorderEngine::Result::Accepted &&
          output.sequences == std::vector<std::uint64_t>{100, 101},
          "In-order packets are emitted immediately");
}

void test_out_of_order_delivery() {
    ReorderEngine engine(10);
    Capture output;

    const auto first = engine.process(make_packet(12), capture_packet, &output);
    const auto second = engine.process(make_packet(10), capture_packet, &output);
    const auto third = engine.process(make_packet(11), capture_packet, &output);

    check(first == ReorderEngine::Result::Buffered,
          "Future packet is buffered");

    check(second == ReorderEngine::Result::Accepted &&
          third == ReorderEngine::Result::Accepted &&
          output.sequences == std::vector<std::uint64_t>{10, 11, 12},
          "Buffered packets are emitted in sequence order");
}

void test_duplicate_buffered_packet() {
    ReorderEngine engine(20);
    Capture output;

    engine.process(make_packet(22), capture_packet, &output);

    const auto result =
        engine.process(make_packet(22), capture_packet, &output);

    check(result == ReorderEngine::Result::Duplicate,
          "Duplicate buffered packet is rejected");

    check(engine.statistics().duplicates == 1,
          "Duplicate counter increments");
}

void test_too_old_packet() {
    ReorderEngine engine(30);
    Capture output;

    engine.process(make_packet(30), capture_packet, &output);

    const auto result =
        engine.process(make_packet(30), capture_packet, &output);

    check(result == ReorderEngine::Result::TooOld,
          "Previously emitted packet is rejected as too old");
}

void test_window_boundary() {
    ReorderEngine engine(100);
    Capture output;

    const auto inside =
        engine.process(make_packet(163), capture_packet, &output);

    const auto outside =
        engine.process(make_packet(164), capture_packet, &output);

    check(inside == ReorderEngine::Result::Buffered,
          "Last position inside the window is accepted");

    check(outside == ReorderEngine::Result::WindowExceeded,
          "Packet outside the window is rejected");
}

void test_gap_recovery() {
    ReorderEngine engine(50);
    Capture output;

    engine.process(make_packet(52), capture_packet, &output);
    engine.process(make_packet(50), capture_packet, &output);
    engine.process(make_packet(51), capture_packet, &output);

    check(output.sequences == std::vector<std::uint64_t>{50, 51, 52},
          "Missing packet arrival releases buffered packets");

    check(engine.next_expected() == 53,
          "Expected sequence advances after recovery");

    check(engine.statistics().packets_emitted == 3,
          "Emission statistics count released packets");
}

void test_feed_b_wins() {
    FeedArbiter arbiter(100);
    Capture output;

    const auto first =
        arbiter.process(make_packet(100, Feed::B), capture_packet, &output);

    const auto second =
        arbiter.process(make_packet(100, Feed::A), capture_packet, &output);

    check(first == FeedArbiter::Result::Accepted,
          "First copy from feed B is accepted");

    check(second == FeedArbiter::Result::DuplicateSuppressed,
          "Alternate copy from feed A is suppressed");

    check(output.sequences == std::vector<std::uint64_t>{100},
          "Only one copy is emitted");
}

void test_feed_a_wins() {
    FeedArbiter arbiter(200);
    Capture output;

    const auto first =
        arbiter.process(make_packet(200, Feed::A), capture_packet, &output);

    const auto second =
        arbiter.process(make_packet(200, Feed::B), capture_packet, &output);

    check(first == FeedArbiter::Result::Accepted &&
          second == FeedArbiter::Result::DuplicateSuppressed,
          "First copy from feed A wins over feed B");
}

void test_arbitration_with_reordering() {
    FeedArbiter arbiter(300);
    Capture output;

    const auto future =
        arbiter.process(make_packet(302, Feed::B), capture_packet, &output);

    const auto expected =
        arbiter.process(make_packet(300, Feed::A), capture_packet, &output);

    const auto duplicate =
        arbiter.process(make_packet(302, Feed::A), capture_packet, &output);

    const auto missing =
        arbiter.process(make_packet(301, Feed::B), capture_packet, &output);

    check(future == FeedArbiter::Result::Buffered,
          "Out-of-order packet from redundant feed is buffered");

    check(duplicate == FeedArbiter::Result::DuplicateSuppressed,
          "Duplicate buffered packet from alternate feed is suppressed");

    check(expected == FeedArbiter::Result::Accepted &&
          missing == FeedArbiter::Result::Accepted &&
          output.sequences == std::vector<std::uint64_t>{300, 301, 302},
          "Arbitration preserves ordered delivery during gap recovery");
}

void test_feed_statistics() {
    FeedArbiter arbiter(400);
    Capture output;

    arbiter.process(make_packet(400, Feed::A), capture_packet, &output);
    arbiter.process(make_packet(400, Feed::B), capture_packet, &output);

    const auto& stats = arbiter.statistics();

    check(stats.feed_a_packets == 1 &&
          stats.feed_b_packets == 1 &&
          stats.duplicates_suppressed == 1,
          "Feed statistics track traffic and suppressed copies");
}

} // namespace

void test_bitmap_tracks_multiple_gaps();

int main() {
    test_in_order_delivery();
    test_out_of_order_delivery();
    test_duplicate_buffered_packet();
    test_too_old_packet();
    test_window_boundary();
    test_gap_recovery();
    test_feed_b_wins();
    test_feed_a_wins();
    test_arbitration_with_reordering();
    test_feed_statistics();
    test_bitmap_tracks_multiple_gaps();

    std::cout << "\n==========================\n";
    std::cout << "Failed: " << failures << '\n';

    return failures == 0 ? 0 : 1;
}

void test_bitmap_tracks_multiple_gaps() {
    ReorderEngine engine(500);
    Capture output;

    engine.process(make_packet(503), capture_packet, &output);
    engine.process(make_packet(501), capture_packet, &output);

    check(engine.received_bitmap() == 10,
          "Bitmap tracks multiple pending sequence positions");

    engine.process(make_packet(500), capture_packet, &output);

    check(output.sequences == std::vector<std::uint64_t>{500, 501},
          "Contiguous packets are emitted while a later gap remains");

    check(engine.received_bitmap() == 2,
          "Bitmap shifts correctly after partial gap recovery");

    engine.process(make_packet(502), capture_packet, &output);

    check(output.sequences == std::vector<std::uint64_t>{500, 501, 502, 503},
          "Final missing packet releases the remaining buffered packet");

    check(engine.received_bitmap() == 0,
          "Bitmap is empty after complete recovery");
}


