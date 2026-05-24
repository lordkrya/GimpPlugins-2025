cmake_minimum_required(VERSION 3.10)
project(PhotoContrast LANGUAGES CXX)

add_executable(example example.cpp)
set_target_properties(example PROPERTIES
    SUFFIX ".exe"
    PREFIX ""
)

target_include_directories(example PRIVATE 
    ${GIMP_INCLUDE_DIRS}
    ${GIMPUI_INCLUDE_DIRS}
    ${GEGL_INCLUDE_DIRS}
    ${BABL_INCLUDE_DIRS}
    ${GTK3_INCLUDE_DIRS}
)

target_link_libraries(example PRIVATE 
    ${GIMP_LIBRARIES}
    ${GIMPUI_LIBRARIES}
    ${GEGL_LIBRARIES}
    ${BABL_LIBRARIES}
    ${GTK3_LIBRARIES}
)

target_compile_options(example PUBLIC 
    ${GIMP_CFLAGS}
    ${GIMPUI_CFLAGS}
    ${GEGL_CFLAGS}
    ${BABL_CFLAGS}
    ${GTK3_CFLAGS}
)
