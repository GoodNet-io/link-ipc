cmake_minimum_required(VERSION 3.22)

if(NOT TARGET GoodNet::sdk)
    project(goodnet_link_ipc
        VERSION   1.0.0
        LANGUAGES CXX)
    find_package(GoodNet REQUIRED)
    include(CTest)
    if(BUILD_TESTING)
        find_package(GTest      REQUIRED)
        find_package(rapidcheck QUIET)
        goodnet_patch_rapidcheck_targets()
        set(GOODNET_BUILD_TESTS ON)
    endif()
endif()

# AF_UNIX path is portable across Linux, macOS, FreeBSD, NetBSD and
# DragonFly — `query_peer_cred` in ipc.cpp routes SO_PEERCRED on
# Linux and LOCAL_PEERCRED elsewhere. Windows 10 1803+ has AF_UNIX
# but Asio's `local::stream_protocol` is conditionally compiled
# behind ASIO_HAS_LOCAL_SOCKETS, and the chmod/unlink rituals don't
# translate. A real Windows port (named pipes + Win32 cred-helper)
# lives in `docs/architecture/cross-platform.ru.md` as a deferred
# track. Until then the plugin skips on Windows so the rest of the
# tree still builds.
if(WIN32)
    message(STATUS
        "goodnet_link_ipc: skipped on Windows — named-pipe port pending")
    return()
endif()

# IPC transport plugin — MIT (common transports per LICENSE convention).
# OBJECT lib for in-tree tests + SHARED plugin entry.

add_library(goodnet_ipc_objects OBJECT
    ipc.cpp
)
target_link_libraries(goodnet_ipc_objects PUBLIC GoodNet::sdk asio::asio Threads::Threads)
target_compile_features(goodnet_ipc_objects PUBLIC cxx_std_23)
target_compile_options(goodnet_ipc_objects PRIVATE
    -Wall -Wextra -Wpedantic -Wno-unused-parameter)
target_include_directories(goodnet_ipc_objects PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(goodnet_ipc_objects PROPERTIES
    POSITION_INDEPENDENT_CODE ON)

add_plugin(goodnet_link_ipc
    plugin_entry.cpp
)
target_link_libraries(goodnet_link_ipc
    PRIVATE goodnet_ipc_objects asio::asio Threads::Threads)

if(GOODNET_BUILD_TESTS)
    add_subdirectory(tests)
endif()
