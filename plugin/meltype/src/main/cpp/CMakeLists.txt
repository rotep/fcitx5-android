cmake_minimum_required(VERSION 3.18)

project(fcitx5-android-plugin-meltype VERSION ${VERSION_NAME})

# For reproducible build
add_link_options("LINKER:--hash-style=gnu,--build-id=none")

# prefab dependency
find_package(fcitx5 REQUIRED CONFIG)
get_target_property(FCITX5_CMAKE_MODULES fcitx5::cmake INTERFACE_INCLUDE_DIRECTORIES)
set(CMAKE_MODULE_PATH ${FCITX5_CMAKE_MODULES} ${CMAKE_MODULE_PATH})
find_package(Fcitx5Core REQUIRED MODULE)

add_library(meltype MODULE meltype.cpp)
target_include_directories(meltype PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../native")
target_compile_features(meltype PRIVATE cxx_std_20)
target_link_libraries(meltype PRIVATE Fcitx5::Core Fcitx5::Utils log dl)

foreach(kind addon inputmethod)
    install(FILES "${kind}.conf" RENAME meltype.conf
            DESTINATION "${FCITX_INSTALL_PKGDATADIR}/${kind}" COMPONENT config)
endforeach()

target_include_directories(meltype SYSTEM PRIVATE
    "${PREBUILT_DIR}/nlohmann_json/include")
