# Unit tests for Keyring Cam. Run with: cmake --workflow --preset linux-x86-64-test

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.5.3
    GIT_SHALLOW    TRUE
    SYSTEM
)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "Keep doctest out of the Debian package" FORCE)
FetchContent_MakeAvailable(doctest)
include("${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake")

add_executable(${PROJECT_NAME}_tests
    test_main.cpp
    camera/test_camera_session.cpp
    camera/test_latest_frame.cpp
    looks/test_apply_lut.cpp
    looks/test_builtin_looks.cpp
    looks/test_colour.cpp
    looks/test_cube_lut.cpp
    looks/test_last_look.cpp
    looks/test_look_library.cpp
    looks/test_preview_table.cpp
    looks/test_surprise.cpp
    photo/test_album.cpp
    photo/test_photo.cpp
    ui/test_camera_model.cpp
    ui/test_gallery.cpp
    ui/test_viewfinder.cpp
    view/test_palette.cpp
    viewmodel/test_camera_viewmodel.cpp
    viewmodel/test_gallery_viewmodel.cpp
)
target_link_libraries(${PROJECT_NAME}_tests
    PRIVATE
        ${PROJECT_NAME}_camera
        ${PROJECT_NAME}_looks
        ${PROJECT_NAME}_ui_model
        ${PROJECT_NAME}_viewmodel
        ${PROJECT_NAME}_photo
        doctest::doctest
)
target_compile_definitions(${PROJECT_NAME}_tests
    PRIVATE
        KEYRINGCAM_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_include_directories(${PROJECT_NAME}_tests
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"  # test helpers such as camera/fake_camera_backend.h
)
keyringcam_strict(${PROJECT_NAME}_tests)

if(CMAKE_CROSSCOMPILING)
    # Test binaries for the CardputerZero cannot run here: copy them to the device and run
    # them there (see CONTRIBUTING.md). The device also gets the real-camera contract tests.
    add_executable(${PROJECT_NAME}_device_tests
        test_main.cpp
        device/test_libcamera_backend.cpp
    )
    target_link_libraries(${PROJECT_NAME}_device_tests
        PRIVATE
            ${PROJECT_NAME}_camera_libcamera
            ${PROJECT_NAME}_camera
            doctest::doctest
    )
    keyringcam_strict(${PROJECT_NAME}_device_tests)
else()
    # One CTest entry per doctest TEST_CASE, so failures are reported by name.
    doctest_discover_tests(${PROJECT_NAME}_tests)
endif()
