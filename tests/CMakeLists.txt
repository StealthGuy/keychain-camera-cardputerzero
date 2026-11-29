# Unit tests for Keychain Camera. Run with: cmake --workflow --preset linux-x86-64-test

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

add_executable(keyringcam_tests
    test_main.cpp
    app/test_camera_link.cpp
    $<$<BOOL:${USE_DESKTOP}>:app/test_desktop_simulator.cpp>
    app/test_key_router.cpp
    app/test_shutter_sound.cpp
    app/test_startup.cpp
    camera/test_camera_session.cpp
    camera/test_i420_layout.cpp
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
    platform/test_assets.cpp
    platform/test_clock.cpp
    platform/test_device_status.cpp
    platform/test_key_input.cpp
    platform/test_screenshot.cpp
    test_logger.cpp
    test_subjects.cpp
    ui/test_camera_model.cpp
    ui/test_gallery.cpp
    ui/test_test_scene.cpp
    ui/test_viewfinder.cpp
    view/test_palette.cpp
    view/test_screens.cpp
    view/test_theme.cpp
    view/test_widgets.cpp
    viewmodel/test_app_viewmodel.cpp
    viewmodel/test_camera_viewmodel.cpp
    viewmodel/test_gallery_viewmodel.cpp
)
target_link_libraries(keyringcam_tests PRIVATE keyringcam_app doctest::doctest)
target_compile_definitions(keyringcam_tests
    PRIVATE
        KEYRINGCAM_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_include_directories(keyringcam_tests
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"  # helpers: support/*.h, camera/fake_camera_backend.h
)
keyringcam_strict(keyringcam_tests)

if(CMAKE_CROSSCOMPILING)
    # Test binaries for the CardputerZero cannot run here: copy them to the device and run
    # them there (see CONTRIBUTING.md). The device also gets the real-camera contract tests.
    add_executable(keyringcam_device_tests
        test_main.cpp
        device/test_key_input.cpp
        device/test_libcamera_backend.cpp
    )
    target_link_libraries(keyringcam_device_tests
        PRIVATE
            keyringcam_camera_libcamera
            keyringcam_platform
            doctest::doctest
    )
    target_include_directories(keyringcam_device_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    keyringcam_strict(keyringcam_device_tests)
else()
    # One CTest entry per doctest TEST_CASE, so failures are reported by name.
    doctest_discover_tests(keyringcam_tests)

    # The whole app, end to end, in the desktop simulator without a window.
    add_test(NAME "the app starts, shows a photo full screen, takes a screenshot and exits"
        COMMAND "${CMAKE_COMMAND}"
            -DAPP=$<TARGET_FILE:keyringcam>
            -DWORK=${CMAKE_CURRENT_BINARY_DIR}/app-smoke
            -DPHOTO=${CMAKE_CURRENT_SOURCE_DIR}/data/photo.jpg
            -P "${CMAKE_CURRENT_SOURCE_DIR}/app_smoke.cmake")
endif()
