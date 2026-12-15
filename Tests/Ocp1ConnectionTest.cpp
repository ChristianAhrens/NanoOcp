#include "NanoOcp1.h"
#include "internal/NanoTimerScheduler.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

using namespace NanoOcp1;

// A null scheduler is rejected at construction in release too, not just by the old debug-only assert.
// Otherwise callbacksOnMessageThread=true would silently fall back to delivering callbacks on the socket
// read thread (dispatchOrCall), defeating the opt-in with no diagnostic.
TEST(Ocp1Connection, NullSchedulerThrows)
{
    EXPECT_THROW({ NanoOcp1Client client(nullptr, std::string{}, 0, /*callbacksOnMessageThread=*/true); },
                 std::invalid_argument);
}

// A valid scheduler constructs (and tears down) without throwing.
TEST(Ocp1Connection, ValidSchedulerConstructs)
{
    auto scheduler = std::make_shared<NanoTimerScheduler>();
    EXPECT_NO_THROW({ NanoOcp1Client client(scheduler, std::string{}, 0, /*callbacksOnMessageThread=*/true); });
}

// dispatchOrCall's synchronous (callbacksOnMessageThread=false) path must contain a throwing
// callback rather than let it escape to the socket read thread's top level (which would std::terminate).
// Mirrors NanoTimerScheduler::State::InvokeUnlocked: asserts in Debug (NDEBUG not defined) so a
// developer can pinpoint it, silently contains in Release so it can't crash the field build.
#if defined(NDEBUG)
TEST(Ocp1Connection, SafeInvokeContainsThrowingCallback)
{
    EXPECT_NO_THROW(Ocp1Connection::SafeInvoke([]() { throw std::runtime_error("boom"); }));
}
#else
TEST(Ocp1Connection, SafeInvokeAssertsOnThrowingCallback)
{
    EXPECT_DEATH(Ocp1Connection::SafeInvoke([]() { throw std::runtime_error("boom"); }), "");
}
#endif
