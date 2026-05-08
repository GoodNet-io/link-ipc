// SPDX-License-Identifier: MIT
/// @file   plugins/links/ipc/tests/test_ipc_conformance.cpp
/// @brief  Instantiates the SDK link teardown conformance suite
///         against `gn::link::ipc::IpcLink`. The TSan teardown
///         race tracked under `project_goodnet_ipc_teardown_tsan
///         _2026-05-05` now fails this plugin's own
///         `nix run .#test -- tsan` rather than a kernel-side
///         cross-plugin runner.

#include <sdk/test/conformance/link_teardown.hpp>
#include <ipc.hpp>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

#include <unistd.h>

namespace gn::test::link::conformance {

template <>
struct LinkTraits<gn::link::ipc::IpcLink> {
    static constexpr const char* scheme = "ipc";

    /// Per-process, per-test socket path. `getpid()` keeps it
    /// unique against parallel ctest runs in the same checkout.
    static std::string socket_path() {
        char buf[128];
        (void)std::snprintf(buf, sizeof(buf),
            "/tmp/goodnet_ipc_conformance_%d_%ld.sock",
            ::getpid(),
            static_cast<long>(
                std::chrono::steady_clock::now()
                    .time_since_epoch().count()));
        return buf;
    }
    static std::string& shared_path() {
        static thread_local std::string path = socket_path();
        return path;
    }
    static std::shared_ptr<gn::link::ipc::IpcLink> make() {
        return std::make_shared<gn::link::ipc::IpcLink>();
    }
    static std::string listen_uri() {
        /// Refresh the path on every fixture instantiation so a
        /// repeat run never collides with a leftover socket inode.
        shared_path() = socket_path();
        std::filesystem::remove(shared_path());
        return "ipc://" + shared_path();
    }
    static std::string connect_uri(std::uint16_t /*port*/) {
        return "ipc://" + shared_path();
    }
    static bool wire_credentials(gn::link::ipc::IpcLink&,
                                  gn::link::ipc::IpcLink&) {
        return true;
    }
};

INSTANTIATE_TYPED_TEST_SUITE_P(
    IpcLink,
    LinkTeardownConformance,
    ::testing::Types<gn::link::ipc::IpcLink>);

}  // namespace gn::test::link::conformance
