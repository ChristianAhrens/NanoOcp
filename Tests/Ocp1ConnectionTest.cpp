#include "NanoOcp1.h"
#include "internal/NanoSocket.h"
#include "internal/NanoTimerScheduler.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>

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

// The tests below drive a real client against a loopback listener, so that they cover the places
// where SafeInvoke is applied and not only SafeInvoke itself.
namespace
{

// A minimal OCP.1 KeepAlive frame.
const ByteVector keepAliveFrame{ 0x3b, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x04, 0x00, 0x01, 0x00, 0x05 };

template <typename Predicate>
bool WaitFor(Predicate predicate)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!predicate())
    {
        if (std::chrono::steady_clock::now() > deadline)
            return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

// Returns the next accepted connection, or nullptr if none arrives in time.
std::unique_ptr<NanoSocket> Accept(const NanoSocket& listener)
{
    std::unique_ptr<NanoSocket> peer;
    WaitFor([&]() { peer.reset(listener.waitForNextConnection()); return peer != nullptr; });
    return peer;
}

bool Send(NanoSocket& peer, const ByteVector& data)
{
    return peer.write(data.data(), static_cast<int>(data.size())) == static_cast<int>(data.size());
}

class Ocp1ConnectionLoopback : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(listener.createListener(0, "127.0.0.1"));
        client = std::make_unique<NanoOcp1Client>(std::make_shared<NanoTimerScheduler>(),
                                                  "127.0.0.1", listener.getBoundPort(),
                                                  /*callbacksOnMessageThread=*/false);
    }

    void TearDown() override
    {
        // Stop the client's threads before the state captured by its callbacks goes away.
        client.reset();
    }

    NanoSocket                      listener;
    std::atomic<int>                calls{ 0 };
    std::unique_ptr<NanoOcp1Client> client;
};

} // namespace

#if defined(NDEBUG)

// Without the containment in dispatchOrCall this terminates the process from the read thread.
TEST_F(Ocp1ConnectionLoopback, ThrowingDataCallbackKeepsReadThreadAlive)
{
    client->onDataReceived = [this](const ByteVector&) -> bool {
        ++calls;
        throw std::runtime_error("boom");
    };

    client->start();
    auto peer = Accept(listener);
    ASSERT_NE(peer, nullptr);

    ASSERT_TRUE(Send(*peer, keepAliveFrame));
    ASSERT_TRUE(WaitFor([this]() { return calls == 1; }));
    ASSERT_TRUE(Send(*peer, keepAliveFrame));
    EXPECT_TRUE(WaitFor([this]() { return calls == 2; }));
    EXPECT_TRUE(client->isConnected());
}

// onConnectionEstablished runs inside start(), before the read thread is launched.
TEST_F(Ocp1ConnectionLoopback, ThrowingEstablishedCallbackStillStartsReading)
{
    client->onConnectionEstablished = []() { throw std::runtime_error("boom"); };
    client->onDataReceived = [this](const ByteVector&) {
        ++calls;
        return true;
    };

    EXPECT_NO_THROW(client->start());
    auto peer = Accept(listener);
    ASSERT_NE(peer, nullptr);

    ASSERT_TRUE(Send(*peer, keepAliveFrame));
    EXPECT_TRUE(WaitFor([this]() { return calls == 1; }));
}

// A throwing onConnectionLost must not skip the reconnect timer restart in connectionLost().
TEST_F(Ocp1ConnectionLoopback, ThrowingLostCallbackStillReconnects)
{
    client->onConnectionLost = [this]() {
        ++calls;
        throw std::runtime_error("boom");
    };

    client->start();
    auto peer = Accept(listener);
    ASSERT_NE(peer, nullptr);

    peer.reset(); // drop the connection from the remote side
    ASSERT_TRUE(WaitFor([this]() { return calls == 1; }));
    EXPECT_NE(Accept(listener), nullptr) << "client did not try to reconnect";
}

#else

// In Debug builds a throwing callback is reported by the assert in SafeInvoke.
TEST_F(Ocp1ConnectionLoopback, ThrowingEstablishedCallbackAsserts)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    client->onConnectionEstablished = []() { throw std::runtime_error("boom"); };

    EXPECT_DEATH(client->start(), "callback threw");
}

#endif
