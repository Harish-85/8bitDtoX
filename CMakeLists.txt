cmake_minimum_required(VERSION 4.1)
project(8bitdoDtoX C)

set(CMAKE_C_STANDARD 17)

find_package(PkgConfig REQUIRED)

pkg_check_modules(LIBEVDEV REQUIRED IMPORTED_TARGET libevdev)

add_executable(8bitdoDtoX-daemon main.c)
add_executable(8bitdoDtoX-cli main-cli.c)


target_link_libraries(8bitdoDtoX-daemon PRIVATE PkgConfig::LIBEVDEV)
target_link_libraries(8bitdoDtoX-cli PRIVATE PkgConfig::LIBEVDEV)
