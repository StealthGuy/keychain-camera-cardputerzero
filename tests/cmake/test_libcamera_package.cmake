# The Debian package must depend on the libcamera the app was linked with. The device SDK
# ships libcamera.so as a plain file, not a link to the versioned one, so only the SONAME tells.
#
# cmake -DWORK=<empty folder> -DCC=<C compiler> -DCMAKE_READELF=<readelf> -DCMAKE_DIR=<cmake/>
#   -P test_libcamera_package.cmake

include("${CMAKE_DIR}/libcamera-package.cmake")

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/empty.c" "int kcam_empty;\n")
foreach(version 0.7 0.8 1.0)
    execute_process(
        COMMAND "${CC}" -shared -fPIC "-Wl,-soname,libcamera.so.${version}"
            -o "${WORK}/libcamera.so" "${WORK}/empty.c"
        COMMAND_ERROR_IS_FATAL ANY
    )
    kcam_libcamera_package("${WORK}/libcamera.so" package)
    if(NOT package STREQUAL "libcamera${version}")
        message(FATAL_ERROR "libcamera.so.${version} gave '${package}'")
    endif()
endforeach()
