# PlaneGCS from FreeCAD, alone (docs/dependencies.md, A-SOLV-1). The eleven files of its folder are downloaded
# unchanged at one commit and checked by their SHA-512; CMakeLists.txt and standalone/ are HackCAD's own (MIT) and
# stand in for the FreeCAD and Boost headers they include. Shared on the desktop triplets (LGPL, A-BLD-1 K3).
set(commit bdfd04f951df2520c80ef7229a83e37b1d89d4a2)
set(files
    Constraints.cpp afc1ad0ac19ef0aae46aebf6125e6384b7fe8446a2648b645734b96bcc5d683b63e8768c14b171449baa90c8927e876f60d0879e2e43b439c8e797828fe37e5b
    Constraints.h 897a2d345170fbdb9d5f42aff81356b68050e30cc586b7bb5bdf7119d44464a0f9dd97da0cbf36eb050835f47317436eb712a6c64a39b706c866c7a7b5d3e9ef
    GCS.cpp 35efcfe26354c68b98dad3a1ed7c1b5ad65bdd70bf107819b58f7504d1122a290376e30387133f844418722a1003b573a5c40e2d0f15914aa169ff2ecbc45400
    GCS.h 815d16a3edaa620aae0ccd27bd8c413448405680d6da9977a3d6bc11575f2d88e0cdd51d4d22991bf701a4503832b3142016d027b3e5b12ccc2b4aa26e1b9ee3
    Geo.cpp c1546602ed8d5c374f5b4e60ec5175691e82b8402502a9cd671f02130dc6bbd3ce9076da0b32e43de552e71c1704adb21c3d7c57c44bbe62fea5c4a8ab859f01
    Geo.h f9b70dc2caa50f781fc2a2f22b6cf55fe09aa2739591e4a9c2c4faa4b70452aa7428e3dd79e5e9e96e4c8521c66d7948b88493b8c467fbf0a3f38b45343f525e
    qp_eq.cpp a6ae6316bb87d37e2c9ab5d3c79817b1a42d479917f4f4ce36ed8dc0a0f33af1944c8e47073702bc00ce01c64a75dfe2cdb876c55540616e3b60f5e42027de94
    qp_eq.h cf0e8d45cc898b77a254b28cad1068827791be18cf764639c47da25199f66466791aeea6c8bd0efdc2b3c91af6a6e974b21a1f9d5e9c9eab01d09d6926d8b28f
    SubSystem.cpp 001a39f23dd40d5ed7e6d4e604c840e102a4c6d95199f9328fb58d2ba2a887fe2f36bd30f00e51cf77dc9839f8e275de9a9c3d2b12e9425ab2e5b1d2a8f62d52
    SubSystem.h 2893bff7154cc034b0cfa966edd02850ced61d54f28e3cf666cdd86583a2cc92ff9ec6de55b40eb3d56ad7ebb9b44dd096607e55321d7c0ff7dc3511c7ba41a9
    Util.h e62d9b3c99a21552a49c8f0398daaffb5e4e13f950ab3b1e9a785a23e002859b245dc03f3cd8ee39c59afb67c3ed5dc827dec0b096816af345f1ce2855591189
    LICENSE d228196d322b7b7bdd4c0839e3dd09e961080d97ca75387080b0ea89e7888f8ac80ab408e955271e2faf51096689150609ade97ce83081fe8251adbe95a5722b)

set(SOURCE_PATH "${CURRENT_BUILDTREES_DIR}/src/planegcs-${VERSION}")
file(REMOVE_RECURSE "${SOURCE_PATH}")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt" "${CMAKE_CURRENT_LIST_DIR}/Sketcher" "${CMAKE_CURRENT_LIST_DIR}/standalone"
    DESTINATION "${SOURCE_PATH}")
file(MAKE_DIRECTORY "${SOURCE_PATH}/Sketcher/App/planegcs")
while(files)
    list(POP_FRONT files name sha512)
    if(name STREQUAL "LICENSE")
        set(path LICENSE)
    else()
        set(path src/Mod/Sketcher/App/planegcs/${name})
    endif()
    vcpkg_download_distfile(download
        URLS "https://raw.githubusercontent.com/FreeCAD/FreeCAD/${commit}/${path}"
        FILENAME "planegcs-${commit}-${name}"
        SHA512 ${sha512})
    if(name STREQUAL "LICENSE")
        set(license "${download}")
    else()
        file(COPY_FILE "${download}" "${SOURCE_PATH}/Sketcher/App/planegcs/${name}")
    endif()
endwhile()

# The one change to FreeCAD's files: Geo.h includes a Boost header whose constants it does not use, and through it
# <cmath>, which it does use.
vcpkg_replace_string("${SOURCE_PATH}/Sketcher/App/planegcs/Geo.h" "#include <boost/math/constants/constants.hpp>"
    "#include <cmath>")

vcpkg_cmake_configure(SOURCE_PATH "${SOURCE_PATH}")
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(PACKAGE_NAME unofficial-planegcs CONFIG_PATH share/unofficial-planegcs)
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")

vcpkg_install_copyright(FILE_LIST "${license}" COMMENT
"PlaneGCS: the files of src/Mod/Sketcher/App/planegcs of FreeCAD, commit ${commit} (tag 26.3),
https://github.com/FreeCAD/FreeCAD. Copyright Konstantinos Poulios and the FreeCAD contributors,
LGPL-2.1-or-later as each file says. Changed: in Geo.h, the line that includes
boost/math/constants/constants.hpp includes <cmath> instead. The build files and the stand-ins for FreeCAD's Base headers and
for Boost.Graph are HackCAD's own, MIT. The licence of FreeCAD, LGPL-2.1, follows.")
