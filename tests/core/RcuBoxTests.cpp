// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/util/RcuBox.h"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <thread>

using namespace clv;

namespace {

struct Payload
{
    static inline std::atomic<int> alive { 0 };
    explicit Payload(int v) : value(v), check(v * 7) { ++alive; }
    ~Payload() { --alive; check = -1; }
    int value;
    int check;
};

} // namespace

TEST_CASE("RcuBox frees a replaced object only after the reader moved on", "[rcu]")
{
    Payload::alive = 0;
    {
        RcuBox<Payload> box;
        box.publish(std::make_unique<Payload>(1));
        CHECK(box.beginRead()->value == 1);
        box.endRead();

        // Reader is "inside a block" holding object 1.
        const auto* held = box.beginRead();
        box.publish(std::make_unique<Payload>(2));
        CHECK(box.retiredCount() == 1);
        CHECK(held->value == 1); // still valid
        box.collect();
        CHECK(box.retiredCount() == 1);
        box.endRead();

        box.collect();
        CHECK(box.retiredCount() == 0);
        CHECK(box.beginRead()->value == 2);
        box.endRead();
        CHECK(Payload::alive == 1);
    }
    CHECK(Payload::alive == 0);
}

TEST_CASE("RcuBox survives a concurrent reader", "[rcu]")
{
    Payload::alive = 0;
    {
        RcuBox<Payload> box;
        box.publish(std::make_unique<Payload>(0));

        std::atomic<bool> stop { false };
        std::atomic<int> errors { 0 };
        std::thread reader([&] {
            int last = 0;
            while (! stop.load())
            {
                const auto* p = box.beginRead();
                if (p->check != p->value * 7 || p->value < last)
                    ++errors;
                last = p->value;
                box.endRead();
            }
        });

        for (int i = 1; i <= 20000; ++i)
            box.publish(std::make_unique<Payload>(i));

        stop = true;
        reader.join();
        box.reclaimAll();

        CHECK(errors == 0);
        CHECK(Payload::alive == 1);
    }
    CHECK(Payload::alive == 0);
}
