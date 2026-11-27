cmake_minimum_required(VERSION 3.16)
project(fcitx5-hyprkey VERSION 1.0.0 LANGUAGES CXX)

# Fcitx5 >= 5.1.5 headers use std::span/std::ranges (C++20).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Fcitx5 (Ubuntu package names: Fcitx5Core, Fcitx5Module)
find_package(PkgConfig REQUIRED)
pkg_check_modules(Fcitx5Core REQUIRED IMPORTED_TARGET Fcitx5Core)
pkg_check_modules(Fcitx5Module REQUIRED IMPORTED_TARGET Fcitx5Module)

# Rust core library path
set(RUST_LIB_DIR "${CMAKE_SOURCE_DIR}/../../core/target/release")
set(RUST_LIB_NAME "hyprkey_core")

# Check if Rust library exists
if(NOT EXISTS "${RUST_LIB_DIR}/lib${RUST_LIB_NAME}.so")
    message(WARNING "Rust library not found at ${RUST_LIB_DIR}/lib${RUST_LIB_NAME}.so")
    message(WARNING "Build it first: cd ../../core && cargo build --release")
endif()

# Sources (KeycodeMap.h is header-only)
set(SOURCES
    src/Engine.cpp
    src/RustBridge.cpp
)

# Create addon shared library
add_library(hyprkey MODULE ${SOURCES})
target_compile_options(hyprkey PRIVATE -Wall -Wextra -Wpedantic)

# Include directories
target_include_directories(hyprkey PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${RUST_LIB_DIR}
)

# Link libraries
target_link_libraries(hyprkey
    PkgConfig::Fcitx5Core
    PkgConfig::Fcitx5Module
    ${RUST_LIB_DIR}/lib${RUST_LIB_NAME}.so
)

# Set output properties
set_target_properties(hyprkey PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    # Set RPATH so addon can find libhyprkey_core.so
    # - $ORIGIN/..         : ~/.local/lib/fcitx5/../ = ~/.local/lib (user-local)
    # - $ORIGIN/../../lib  : /usr/lib/fcitx5/../../lib = /usr/lib (system)
    BUILD_RPATH "$ORIGIN/..;$ORIGIN/../../lib"
    INSTALL_RPATH "$ORIGIN/..;$ORIGIN/../../lib"
)

# Get Fcitx5 addon install paths (with fallback for CI)
pkg_get_variable(FCITX5_ADDON_DIR Fcitx5Core addondir)
pkg_get_variable(FCITX5_LIB_DIR Fcitx5Core libdir)

# Fallback to standard paths if pkg-config doesn't provide them
if(NOT FCITX5_ADDON_DIR)
    set(FCITX5_ADDON_DIR "${CMAKE_INSTALL_PREFIX}/share/fcitx5/addon")
endif()
if(NOT FCITX5_LIB_DIR)
    set(FCITX5_LIB_DIR "${CMAKE_INSTALL_PREFIX}/lib")
endif()

# Install targets
install(TARGETS hyprkey
    LIBRARY DESTINATION "${FCITX5_LIB_DIR}/fcitx5"
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/hyprkey-addon.conf"
    DESTINATION "${FCITX5_ADDON_DIR}"
    RENAME "hyprkey.conf"
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/hyprkey.conf"
    DESTINATION "${FCITX5_ADDON_DIR}/inputmethod"
)

install(FILES "${RUST_LIB_DIR}/lib${RUST_LIB_NAME}.so"
    DESTINATION "${FCITX5_LIB_DIR}"
)

# User-local install target (no sudo needed)
add_custom_target(install-user
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/scripts/install.sh"
    COMMENT "Installing to user-local Fcitx5 paths"
    DEPENDS hyprkey
)

message(STATUS "Fcitx5 addon dir: ${FCITX5_ADDON_DIR}")
message(STATUS "Fcitx5 lib dir: ${FCITX5_LIB_DIR}")
message(STATUS "Rust core lib: ${RUST_LIB_DIR}/lib${RUST_LIB_NAME}.so")

# =============================================================================
# Testing Configuration (optional - only if GTest is available)
# =============================================================================
option(BUILD_TESTS "Build unit tests" OFF)

if(BUILD_TESTS)
    find_package(GTest REQUIRED)
    if(GTest_FOUND)
        enable_testing()
        include(GoogleTest)

        # KeycodeMap tests (header-only, no Fcitx5 dependencies)
        add_executable(keycodemap_test tests/KeycodeMapTest.cpp)
        target_include_directories(keycodemap_test PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
        )
        target_link_libraries(keycodemap_test GTest::gtest GTest::gtest_main)
        target_compile_options(keycodemap_test PRIVATE -Wall -Wextra -Wpedantic)
        gtest_discover_tests(keycodemap_test)

        # RustBridge UTF-8 conversion tests
        add_executable(rustbridge_test tests/RustBridgeTest.cpp src/RustBridge.cpp)
        target_include_directories(rustbridge_test PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${RUST_LIB_DIR}
        )
        target_link_libraries(rustbridge_test
            GTest::gtest
            GTest::gtest_main
            ${RUST_LIB_DIR}/lib${RUST_LIB_NAME}.so
        )
        target_compile_options(rustbridge_test PRIVATE -Wall -Wextra -Wpedantic)
        set_target_properties(rustbridge_test PROPERTIES
            BUILD_RPATH "$ORIGIN/../../lib;$ORIGIN/../..;${RUST_LIB_DIR}"
        )
        gtest_discover_tests(rustbridge_test)

        message(STATUS "Tests enabled - will build keycodemap_test and rustbridge_test")
    endif()
endif()

# =============================================================================
# Headless engine tests (no display, no compositor)
#
# A real Fcitx5 Instance loads the built addon and drives it with a recording
# input context, so the full key path is covered. Run with the addon visible to
# Fcitx:
#   ctest --test-dir build -R headless --output-on-failure
# =============================================================================
option(BUILD_HEADLESS_TESTS "Build the headless engine tests" ON)

if(BUILD_HEADLESS_TESTS)
    add_executable(headless_engine_test tests/HeadlessEngineTest.cpp)
    target_include_directories(headless_engine_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    target_link_libraries(headless_engine_test
        PkgConfig::Fcitx5Core
        PkgConfig::Fcitx5Module
    )
    target_compile_options(headless_engine_test PRIVATE -Wall -Wextra)

    # Fcitx5 finds the addon library through FCITX_ADDON_DIRS and its .conf
    # through <XDG_DATA_DIRS>/fcitx5/addon, so stage the conf in the build tree.
    add_custom_command(TARGET headless_engine_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:headless_engine_test>/data/fcitx5/addon"
            "$<TARGET_FILE_DIR:headless_engine_test>/data/fcitx5/inputmethod"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/data/hyprkey-addon.conf"
            "$<TARGET_FILE_DIR:headless_engine_test>/data/fcitx5/addon/hyprkey.conf"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/data/hyprkey.conf"
            "$<TARGET_FILE_DIR:headless_engine_test>/data/fcitx5/inputmethod/hyprkey.conf"
    )

    enable_testing()
    add_test(NAME headless_engine
        COMMAND ${CMAKE_COMMAND} -E env
            "FCITX_ADDON_DIRS=$<TARGET_FILE_DIR:headless_engine_test>"
            "FCITX_DATA_DIRS=$<TARGET_FILE_DIR:headless_engine_test>/data:/usr/share"
            "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:headless_engine_test>"
            "$<TARGET_FILE:headless_engine_test>" --disable=all --enable=hyprkey
    )
endif()
