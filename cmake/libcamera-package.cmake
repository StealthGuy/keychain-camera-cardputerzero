# kcam_libcamera_package(<libcamera.so> <variable>)
# The Debian package that owns a libcamera library, read from the SONAME the app links
# against: libcamera.so.0.8 comes from libcamera0.8. A name written by hand goes stale with
# every libcamera release, and the package then cannot be installed.
function(kcam_libcamera_package library variable)
    execute_process(
        COMMAND "${CMAKE_READELF}" -d "${library}"
        OUTPUT_VARIABLE dynamic_section
        ERROR_VARIABLE error
        RESULT_VARIABLE result
    )
    if(NOT result EQUAL 0 OR NOT dynamic_section MATCHES "SONAME[^\n]*\\[libcamera\\.so\\.([0-9.]+)\\]")
        message(FATAL_ERROR "${library} has no libcamera SONAME ${error}")
    endif()
    set(${variable} "libcamera${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()
