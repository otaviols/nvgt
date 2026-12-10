vcpkg_check_linkage(ONLY_STATIC_LIBRARY)

# The author's Bitbucket repository is gone (HTTP 410). This is a mirror of it, at a commit by the author.
vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO michelerenzullo/pffft_pommier
    REF 02fe7715a5bf8bfd914681c53429600f94e0f536
    SHA512 6f4f1029dbd72d8a548b5eff24ed202688a5adcef8b4b171be32f09a7a73481e244c1de739a9841ae75afe628747a2fb1e0618c538923eb3e8454ce3d354e69c
    HEAD_REF master
    PATCHES
        fix-invalid-command.patch
)

file(COPY "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt" DESTINATION "${SOURCE_PATH}")

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS_DEBUG
        -DDISABLE_INSTALL_HEADERS=ON
)

vcpkg_cmake_install()
vcpkg_cmake_config_fixup()

file(COPY "${CMAKE_CURRENT_LIST_DIR}/copyright" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")