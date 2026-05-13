// SPDX-License-Identifier: MIT
/// @file   plugins/links/ipc/tests/test_ipc_platform.cpp
/// @brief  Cross-platform contract for the IPC plugin.
///
/// The plugin sources compile on every POSIX target (Linux,
/// macOS, FreeBSD, NetBSD, DragonFly). `query_peer_cred()` in
/// `ipc.cpp` reads `SO_PEERCRED` on Linux and `LOCAL_PEERCRED`
/// elsewhere; platforms without either fall back to the
/// parent-dir 0700 gate and a debug log. This TU asserts the
/// same-uid listen → connect handshake works on whatever
/// platform CI is running today; the cross-uid rejection path
/// needs multi-process orchestration and lives in the security
/// integration test set rather than the plugin's unit suite.

#include <gtest/gtest.h>

#include <ipc.hpp>

#include <sdk/cpp/test/poll.hpp>
#include <sdk/cpp/test/stub_host.hpp>
#include <sdk/host_api.h>

#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

namespace {

using namespace std::chrono_literals;
using gn::link::ipc::IpcLink;
using StubHost = gn::sdk::test::LinkStub;

inline host_api_t make_stub_api(StubHost& h) noexcept {
    return gn::sdk::test::make_link_host_api(h);
}

std::string make_socket_path(const char* tag) {
    char buf[160];
    (void)std::snprintf(buf, sizeof(buf),
        "/tmp/goodnet_ipc_platform_%s_%d_%ld.sock",
        tag, ::getpid(),
        static_cast<long>(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    return buf;
}

}  // namespace

TEST(IpcLinkPlatform, ListenCreatesSocketOnAnyPosix) {
    const auto path = make_socket_path("listen");
    const auto uri  = "ipc://" + path;

    auto t = std::make_shared<IpcLink>();
    StubHost h;
    auto api = make_stub_api(h);
    t->set_host_api(&api);

    ASSERT_EQ(t->listen(uri), GN_OK);
    EXPECT_TRUE(std::filesystem::exists(path));

    t->shutdown();
    EXPECT_FALSE(std::filesystem::exists(path));
}

TEST(IpcLinkPlatform, SameUidConnectSucceeds) {
    const auto path = make_socket_path("connect");
    const auto uri  = "ipc://" + path;

    auto server = std::make_shared<IpcLink>();
    StubHost hs;
    auto api_s = make_stub_api(hs);
    server->set_host_api(&api_s);
    ASSERT_EQ(server->listen(uri), GN_OK);

    auto client = std::make_shared<IpcLink>();
    StubHost hc;
    auto api_c = make_stub_api(hc);
    client->set_host_api(&api_c);
    ASSERT_EQ(client->connect(uri), GN_OK);

    /// Server should observe one `notify_connect` from the same-uid
    /// peer — the peercred gate accepts because cr_uid == geteuid().
    EXPECT_TRUE(gn::sdk::test::wait_for(
        [&] { return hs.connects.load() >= 1; }, 2s));

    client->shutdown();
    server->shutdown();
}
