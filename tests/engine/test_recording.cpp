#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "atugcc/engine/recording.hpp"
#include "engine/backend_access.hpp"

namespace {

using atugcc::engine::RecordedCall;
using atugcc::engine::Recorder;
using atugcc::engine::toString;

void record(Recorder& r, RecordedCall c) {
    atugcc::engine::detail::BackendAccess::record(r, std::move(c));
}

TEST(Recording, ToStringTwoArgs) {
    const RecordedCall call{.system = "window", .op = "resize", .args = {"800", "600"}};
    EXPECT_EQ(toString(call), "window.resize(800, 600)");
}

TEST(Recording, ToStringNoArgs) {
    const RecordedCall call{.system = "window", .op = "pumpEvents", .args = {}};
    EXPECT_EQ(toString(call), "window.pumpEvents()");
}

TEST(Recording, ToStringOneArg) {
    const RecordedCall call{.system = "rhi", .op = "submit", .args = {"batch#1"}};
    EXPECT_EQ(toString(call), "rhi.submit(batch#1)");
}

TEST(Recording, Equality) {
    const RecordedCall base{.system = "window", .op = "resize", .args = {"800", "600"}};
    const RecordedCall same{.system = "window", .op = "resize", .args = {"800", "600"}};
    EXPECT_EQ(base, same);

    const RecordedCall diffSystem{.system = "input", .op = "resize", .args = {"800", "600"}};
    EXPECT_NE(base, diffSystem);

    const RecordedCall diffOp{.system = "window", .op = "move", .args = {"800", "600"}};
    EXPECT_NE(base, diffOp);

    const RecordedCall diffArgs{.system = "window", .op = "resize", .args = {"1024", "768"}};
    EXPECT_NE(base, diffArgs);
}

TEST(Recorder, KeepsOrder) {
    Recorder recorder;
    const RecordedCall c1{.system = "window", .op = "init", .args = {}};
    const RecordedCall c2{.system = "window", .op = "resize", .args = {"800", "600"}};
    const RecordedCall c3{.system = "window", .op = "close", .args = {}};
    record(recorder, c1);
    record(recorder, c2);
    record(recorder, c3);
    const std::vector<RecordedCall> expected{c1, c2, c3};
    EXPECT_EQ(recorder.calls(), expected);
}

TEST(Recorder, LinesAreToStringOfEach) {
    Recorder recorder;
    record(recorder, {.system = "window", .op = "init", .args = {}});
    record(recorder, {.system = "window", .op = "resize", .args = {"800", "600"}});
    const std::vector<std::string> expectedLines = {
        "window.init()",
        "window.resize(800, 600)",
    };
    EXPECT_EQ(recorder.lines(), expectedLines);
}

TEST(Recorder, ClearEmpties) {
    Recorder recorder;
    record(recorder, {.system = "window", .op = "pumpEvents", .args = {}});
    ASSERT_EQ(recorder.calls().size(), 1u);
    ASSERT_EQ(recorder.lines().size(), 1u);

    recorder.clear();
    EXPECT_TRUE(recorder.calls().empty());
    EXPECT_TRUE(recorder.lines().empty());

    const RecordedCall later{.system = "rhi", .op = "submit", .args = {"batch#1"}};
    record(recorder, later);
    ASSERT_EQ(recorder.calls().size(), 1u);
    EXPECT_EQ(recorder.calls().front(), later);
    ASSERT_EQ(recorder.lines().size(), 1u);
    EXPECT_EQ(recorder.lines().front(), "rhi.submit(batch#1)");
}

TEST(Recorder, InterleavedSystemsKeepOneOrder) {
    Recorder recorder;
    record(recorder, {.system = "window", .op = "pumpEvents", .args = {}});
    record(recorder, {.system = "input", .op = "poll", .args = {}});
    record(recorder, {.system = "window", .op = "swapBuffers", .args = {}});
    record(recorder, {.system = "rhi", .op = "submit", .args = {"draw#1"}});
    const std::vector<std::string> expectedLines = {
        "window.pumpEvents()",
        "input.poll()",
        "window.swapBuffers()",
        "rhi.submit(draw#1)",
    };
    EXPECT_EQ(recorder.lines(), expectedLines);
}

TEST(RecorderListener, CalledOncePerAddInOrder) {
    Recorder recorder;
    std::vector<std::string> seen;
    recorder.setListener([&seen](const RecordedCall& call) {
        seen.push_back(toString(call));
    });
    record(recorder, {.system = "window", .op = "init", .args = {}});
    record(recorder, {.system = "rhi", .op = "draw", .args = {"mesh#1"}});
    const std::vector<std::string> expected = {
        "window.init()",
        "rhi.draw(mesh#1)",
    };
    EXPECT_EQ(seen, expected);
}

TEST(RecorderListener, CalledAfterAppend) {
    Recorder recorder;
    std::size_t callIndex = 0;
    recorder.setListener([&recorder, &callIndex](const RecordedCall& received) {
        ++callIndex;
        ASSERT_EQ(recorder.calls().size(), callIndex);
        EXPECT_EQ(recorder.calls().back(), received);
    });
    record(recorder, {.system = "window", .op = "a", .args = {}});
    record(recorder, {.system = "window", .op = "b", .args = {}});
    EXPECT_EQ(callIndex, 2u);
}

TEST(RecorderListener, ReceivesACopy) {
    Recorder recorder;
    RecordedCall captured;
    recorder.setListener([&recorder, &captured](const RecordedCall& received) {
        recorder.clear();
        EXPECT_TRUE(recorder.calls().empty());
        captured = received;
    });
    // An argument longer than the small-string buffer: if the listener got a reference into the
    // list instead of a copy, clear() frees its memory and the read below is a use after free
    // (reported by the linux-x64-asan preset).
    const RecordedCall call{.system = "window", .op = "resize",
                            .args = {"800", "a-value-longer-than-the-small-string-buffer"}};
    record(recorder, call);
    EXPECT_EQ(captured, call);
}

TEST(RecorderListener, EmptyListenerDetaches) {
    Recorder recorder;
    int count = 0;
    recorder.setListener([&count](const RecordedCall&) { ++count; });
    record(recorder, {.system = "window", .op = "a", .args = {}});
    EXPECT_EQ(count, 1);

    recorder.setListener({});
    record(recorder, {.system = "window", .op = "b", .args = {}});
    EXPECT_EQ(count, 1);
    EXPECT_EQ(recorder.calls().size(), 2u);
}

TEST(RecorderListener, StaysAttachedAfterClear) {
    Recorder recorder;
    int count = 0;
    recorder.setListener([&count](const RecordedCall&) { ++count; });
    record(recorder, {.system = "window", .op = "a", .args = {}});
    EXPECT_EQ(count, 1);

    recorder.clear();
    EXPECT_TRUE(recorder.calls().empty());

    record(recorder, {.system = "window", .op = "b", .args = {}});
    EXPECT_EQ(count, 2);
    EXPECT_EQ(recorder.calls().size(), 1u);
}

TEST(RecorderListener, AcceptsMoveOnlyState) {
    Recorder recorder;
    auto counter = std::make_unique<int>(0);
    const int* p = counter.get();
    recorder.setListener([count = std::move(counter)](const RecordedCall&) {
        ++(*count);
    });
    record(recorder, {.system = "window", .op = "a", .args = {}});
    record(recorder, {.system = "window", .op = "b", .args = {}});
    EXPECT_EQ(*p, 2);
}

TEST(RecorderListener, SetListenerInsideReplaces) {
    Recorder recorder;
    int firstCount = 0;
    int secondCount = 0;
    // The listener uses its own state after replacing itself. Its captures are larger than the
    // function's small buffer, so they live on the heap: if add let setListener destroy the
    // running listener, the reads below would be a use after free (linux-x64-asan) and the
    // count would come from freed memory.
    std::array<char, 64> mark{};
    mark.fill('x');
    recorder.setListener([&recorder, &firstCount, &secondCount, mark](const RecordedCall&) {
        recorder.setListener([&secondCount](const RecordedCall&) {
            ++secondCount;
        });
        if (mark.back() == 'x') {
            ++firstCount;
        }
    });
    record(recorder, {.system = "window", .op = "first", .args = {}});
    EXPECT_EQ(firstCount, 1);
    EXPECT_EQ(secondCount, 0);

    record(recorder, {.system = "window", .op = "second", .args = {}});
    EXPECT_EQ(firstCount, 1);
    EXPECT_EQ(secondCount, 1);
}

TEST(RecorderListener, DetachInsideStops) {
    Recorder recorder;
    int count = 0;
    std::array<char, 64> mark{};  // heap-stored captures, used after detaching (see above)
    mark.fill('x');
    recorder.setListener([&recorder, &count, mark](const RecordedCall&) {
        recorder.setListener({});
        if (mark.back() == 'x') {
            ++count;
        }
    });
    record(recorder, {.system = "window", .op = "first", .args = {}});
    EXPECT_EQ(count, 1);

    record(recorder, {.system = "window", .op = "second", .args = {}});
    EXPECT_EQ(count, 1);
    EXPECT_EQ(recorder.calls().size(), 2u);
}

TEST(RecorderListener, ThrowLeavesAddAndKeepsListener) {
    Recorder recorder;
    int count = 0;
    recorder.setListener([&count](const RecordedCall&) {
        ++count;
        if (count == 1) {
            throw std::runtime_error("listener failure");
        }
    });
    EXPECT_THROW(record(recorder, {.system = "window", .op = "throwing", .args = {}}), std::runtime_error);
    EXPECT_EQ(recorder.calls().size(), 1u);
    EXPECT_EQ(count, 1);

    EXPECT_NO_THROW(record(recorder, {.system = "window", .op = "normal", .args = {}}));
    EXPECT_EQ(recorder.calls().size(), 2u);
    EXPECT_EQ(count, 2);
}

TEST(RecorderListener, SetListenerOutsideThenAdd) {
    Recorder recorder;
    int firstCount = 0;
    int secondCount = 0;
    recorder.setListener([&firstCount](const RecordedCall&) { ++firstCount; });
    recorder.setListener([&secondCount](const RecordedCall&) { ++secondCount; });
    record(recorder, {.system = "window", .op = "test", .args = {}});
    record(recorder, {.system = "window", .op = "again", .args = {}});  // a stale flag would lose it here
    EXPECT_EQ(firstCount, 0);
    EXPECT_EQ(secondCount, 2);
}

} // namespace
