cmake_minimum_required(VERSION 3.10)
project(PhotoContrast LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

set(PC_CFLAGS -Wall -Wextra -fconcepts-diagnostics-depth=2 -Wno-unused-parameter)
set(OTHER_CFLAGS ${GIMP_CFLAGS} ${GIMPUI_CFLAGS} ${GEGL_CFLAGS} ${BABL_CFLAGS} ${GTK3_CFLAGS})
add_compile_options(${PC_CFLAGS} ${OTHER_CFLAGS})

find_package(PkgConfig REQUIRED)
pkg_check_modules(GIMP REQUIRED gimp-3.0)
pkg_check_modules(GIMPUI REQUIRED gimpui-3.0)
pkg_check_modules(GEGL REQUIRED gegl-0.4)
pkg_check_modules(BABL REQUIRED babl-0.1)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)


add_subdirectory(src)
#add_subdirectory(share)
