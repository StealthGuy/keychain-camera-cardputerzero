# Unit tests for Keyring Cam. Run with: cmake --workflow --preset linux-x86-64-test

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.5.3
    GIT_SHALLOW    TRUE
    SYSTEM
)
FetchContent_MakeAvailable(doctest)
include("${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake")

add_executable(${PROJECT_NAME}_tests
    test_main.cpp
    looks/test_apply_lut.cpp
    looks/test_colour.cpp
    looks/test_cube_lut.cpp
    looks/test_look_library.cpp
    looks/test_preview_table.cpp
    looks/test_surprise.cpp
)
target_link_libraries(${PROJECT_NAME}_tests
    PRIVATE
        ${PROJECT_NAME}_looks
        doctest::doctest
)
keyringcam_strict(${PROJECT_NAME}_tests)

# One CTest entry per doctest TEST_CASE, so failures are reported by name.
doctest_discover_tests(${PROJECT_NAME}_tests)
