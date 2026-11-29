# SPDX-License-Identifier: MIT
#
# Keychain Camera in layers, each a library that only uses the ones above it:
#
#   looks, camera, logger     colour looks, camera sessions, logging: plain C++
#   photo, ui                 photo files and pure screen logic
#   viewmodel                 what each page shows and what the keys do (LVGL subjects)
#   platform                  assets and fonts, keyboard, device status, screenshots
#   view                      screens and widgets
#   app                       puts it all together; the executable is main.cpp
#
# Every file includes others by their path from this folder, e.g. "looks/cube_lut.h".

# keyringcam_library(<name> <source>... [LINKS <target>...])
function(keyringcam_library name)
    cmake_parse_arguments(ARG "" "" "LINKS" ${ARGN})
    add_library(keyringcam_${name} STATIC ${ARG_UNPARSED_ARGUMENTS})
    target_include_directories(keyringcam_${name} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(keyringcam_${name} PUBLIC ${ARG_LINKS})
    keyringcam_strict(keyringcam_${name})
endfunction()

keyringcam_library(looks
    looks/apply_lut.cpp
    looks/colour.cpp
    looks/cube_lut.cpp
    looks/last_look.cpp
    looks/look_library.cpp
    looks/preview_table.cpp
    looks/surprise.cpp
)
keyringcam_library(camera
    camera/camera_session.cpp
    camera/i420_layout.cpp
    camera/latest_frame.cpp
    LINKS Threads::Threads
)
keyringcam_library(logger logger/logger.cpp LINKS fmt::fmt)
keyringcam_library(photo
    photo/album.cpp
    photo/photo.cpp
    LINKS keyringcam_looks keyringcam_camera keyringcam::jpeg
)
keyringcam_library(ui
    ui/camera_model.cpp
    ui/gallery.cpp
    ui/test_scene.cpp
    ui/viewfinder.cpp
    LINKS keyringcam_looks keyringcam_camera
)
keyringcam_library(viewmodel
    reactive/subjects.cpp
    viewmodel/app_viewmodel.cpp
    viewmodel/camera_viewmodel.cpp
    viewmodel/gallery_viewmodel.cpp
    LINKS lvgl keyringcam_ui keyringcam_photo
)
keyringcam_library(platform
    platform/assets.cpp
    platform/clock.cpp
    platform/device_status.cpp
    platform/key_input.cpp
    platform/screenshot.cpp
    LINKS lvgl keyringcam_logger keyringcam_photo keyringcam::png
)
target_compile_definitions(keyringcam_platform PRIVATE
    APP_NAME="${APP_NAME}"
    APP_SOURCE_ASSETS_ROOT="${PROJECT_SOURCE_DIR}/assets"
)
keyringcam_library(view
    view/theme.cpp
    view/screens/camera_screen.cpp
    view/screens/gallery_screen.cpp
    view/screens/page_screen.cpp
    view/widgets/help_card.cpp
    view/widgets/key_bar.cpp
    view/widgets/notice_bar.cpp
    view/widgets/rgb565_image.cpp
    view/widgets/title_bar.cpp
    LINKS keyringcam_viewmodel keyringcam_platform
)
keyringcam_library(app
    app/app.cpp
    app/camera_link.cpp
    app/key_router.cpp
    app/screen_manager.cpp
    app/shutter_sound.cpp
    app/startup.cpp
    $<$<BOOL:${USE_DESKTOP}>:app/desktop_simulator.cpp>
    LINKS keyringcam_view miniaudio
)
target_compile_definitions(keyringcam_app PRIVATE
    APP_CONFIG_FILE="${APP_CONFIG_FILE}"
    APP_FRAMEBUFFER_DEVICE="${APP_FRAMEBUFFER_DEVICE}"
)

if(NOT USE_DESKTOP)
    # The real camera exists only on the device; tests use a fake one.
    keyringcam_library(camera_libcamera
        camera/libcamera_backend.cpp
        LINKS keyringcam_camera keyringcam_photo cm0_camera cm0_camera_base
    )
    target_link_libraries(keyringcam_app PUBLIC keyringcam_camera_libcamera)
endif()

add_executable(keyringcam main.cpp)
target_link_libraries(keyringcam PRIVATE keyringcam_app)
# build/<preset>/<config>/keyringcam, where the documentation says it is.
set_target_properties(keyringcam PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
keyringcam_strict(keyringcam)
