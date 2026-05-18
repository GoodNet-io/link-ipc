# Changelog — goodnet-link-ipc

All notable changes to this plugin are listed here. The format
follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/);
versions track the kernel ABI through `gn_link_vtable_t`.

## [Unreleased]

### Cross-platform peer-cred + CMake guard

Peer credentials (`SO_PEERCRED` on Linux, `LOCAL_PEERCRED` on
BSD/macOS) are now resolved through a portable wrapper instead
of an unconditional Linux struct. The CMake guard gates the
build on platforms where `AF_UNIX SOCK_STREAM` is supported and
peer-cred is reachable; other platforms skip the plugin
cleanly rather than fail the kernel build.

### Stalled-recv park

The receive path treats `LIMIT_REACHED` as transient. When the
inbound queue saturates, the session parks the recv loop until
the kernel drains via `notify_inbound_bytes`, rather than
spinning or dropping the connection. Closes the IPC half of
the B-LINKS-06 backpressure work.

## [1.0.0-rc1] — 2026-05-08

Initial release. Brings the legacy in-tree `links/ipc` link
forward as a v1 GoodNet link plugin.

### Added

- AF_UNIX SOCK_STREAM transport with `ipc://<path>` URI scheme.
  Listener applies path normalisation (`..`-traversal rejected)
  and binds with peer-cred enforcement.
- Cross-UID gate — peer-cred is read on accept; connections
  whose UID differs from the listening process are rejected
  before the kernel sees the conn-state up. In-process bridges
  declaring `gn_trust_class = IntraNode` on the IPC link
  receive the matching trust upgrade per
  `docs/contracts/security-trust.en.md` §3.
- Multi-threaded `io_context` worker pool sized to half
  `hardware_concurrency()`. The single-thread bottleneck of the
  legacy implementation is gone; throughput scales with the
  number of concurrent connections.
- SDK link teardown conformance — disconnect emit is serialized
  with the shutdown flag, and every published conn is tracked
  so `shutdown()` on the caller thread sees every active
  session and emits the matching `DISCONNECTED` notification.
- IntraNode bridge pattern documented through the kernel host
  API surface (`docs/contracts/host-api.en.md` §8.1).
