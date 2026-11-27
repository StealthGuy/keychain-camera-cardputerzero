# Quality gates for code owned by Keyring Cam.
#
# The template code keeps the template's settings; everything Keyring Cam adds
# goes through keyringcam_strict() so it is held to a stricter standard:
# warnings are errors, Debug builds run AddressSanitizer and UBSan, and
# clang-tidy can be enabled with -DKEYRINGCAM_CLANG_TIDY=ON.

option(KEYRINGCAM_SANITIZE "Build Keyring Cam code with ASan and UBSan in Debug" ${USE_DESKTOP})
option(KEYRINGCAM_CLANG_TIDY "Run clang-tidy while compiling Keyring Cam code" OFF)

if(KEYRINGCAM_CLANG_TIDY)
    find_program(KEYRINGCAM_CLANG_TIDY_EXE
        NAMES clang-tidy
        HINTS "${CMAKE_CURRENT_SOURCE_DIR}/.venv/bin"
        REQUIRED
    )
endif()

function(keyringcam_strict target)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror>
    )
    if(KEYRINGCAM_SANITIZE)
        set(sanitize_flags -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
        target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:${sanitize_flags}>)
        # INTERFACE so every executable that links this target also links the runtimes.
        get_target_property(target_type ${target} TYPE)
        if(target_type STREQUAL "EXECUTABLE")
            target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:${sanitize_flags}>)
        else()
            target_link_options(${target} INTERFACE $<$<CONFIG:Debug>:${sanitize_flags}>)
        endif()
    endif()
    if(KEYRINGCAM_CLANG_TIDY)
        set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY "${KEYRINGCAM_CLANG_TIDY_EXE}")
    endif()
endfunction()
