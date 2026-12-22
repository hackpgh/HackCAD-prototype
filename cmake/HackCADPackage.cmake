# What tools/package.py needs to make the release package of this build (R-APP-910): the app, its version, the
# system it is built for, and where vcpkg and Qt keep the libraries and Qt plugins it ships. Written at generate time
# into <build>/package_inputs.json; `python3 tools/package.py make <build>` reads it.
if(CMAKE_OSX_ARCHITECTURES)
    set(hackcad_package_processor "${CMAKE_OSX_ARCHITECTURES}")
else()
    set(hackcad_package_processor "${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(hackcad_package_vcpkg "")
if(VCPKG_INSTALLED_DIR AND VCPKG_TARGET_TRIPLET)
    set(hackcad_package_vcpkg "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
endif()

function(hackcad_package_path out relative)
    if(IS_ABSOLUTE "${relative}")
        set(${out} "${relative}" PARENT_SCOPE)
    else()
        set(${out} "${QT6_INSTALL_PREFIX}/${relative}" PARENT_SCOPE)
    endif()
endfunction()
hackcad_package_path(hackcad_package_qt_plugins "${QT6_INSTALL_PLUGINS}")
hackcad_package_path(hackcad_package_qt_libs "${QT6_INSTALL_LIBS}")
hackcad_package_path(hackcad_package_qt_bins "${QT6_INSTALL_BINS}")

# Each value as a JSON string: backslashes of Windows paths become forward slashes, which Python reads on every system.
set(hackcad_package_json "{\n")
foreach(pair IN ITEMS
        "app=$<TARGET_FILE:HackCAD>"
        "version=${HACKCAD_VERSION}"
        "system=${CMAKE_SYSTEM_NAME}"
        "processor=${hackcad_package_processor}"
        "cmake=${CMAKE_COMMAND}"
        "vcpkg=${hackcad_package_vcpkg}"
        "qt_prefix=${QT6_INSTALL_PREFIX}"
        "qt_plugins=${hackcad_package_qt_plugins}"
        "qt_libs=${hackcad_package_qt_libs}"
        "qt_bins=${hackcad_package_qt_bins}"
        "qt_version=${Qt6_VERSION}")
    string(FIND "${pair}" "=" split)
    string(SUBSTRING "${pair}" 0 ${split} key)
    math(EXPR split "${split} + 1")
    string(SUBSTRING "${pair}" ${split} -1 value)
    string(REPLACE "\\" "/" value "${value}")
    string(REPLACE "\"" "\\\"" value "${value}")
    string(APPEND hackcad_package_json "  \"${key}\": \"${value}\",\n")
endforeach()
string(APPEND hackcad_package_json "  \"generator\": \"CMake\"\n}\n")
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/package_inputs.json" CONTENT "${hackcad_package_json}")
