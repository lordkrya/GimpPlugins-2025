cmake_minimum_required(VERSION 3.10)
project(PhotoContrast LANGUAGES CXX)


add_library(UtilitiesLib INTERFACE)
target_include_directories(UtilitiesLib INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utilities/include/>
)


add_library(ProceduresLib STATIC
    procedures/grayscale.cpp
    procedures/gaussian_blur.cpp
    procedures/normalizing_the_histogram.cpp
    procedures/post_processing.cpp
    procedures/photo_contrast.cpp
)

target_link_libraries(ProceduresLib PUBLIC
    UtilitiesLib
    ${GIMP_LIBRARIES}
    ${GIMPUI_LIBRARIES}
    ${GEGL_LIBRARIES}
    ${BABL_LIBRARIES}
    ${GTK3_LIBRARIES}
)

target_include_directories(ProceduresLib PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/procedures/include/>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>
    $<BUILD_INTERFACE:${GIMP_INCLUDE_DIRS}>
    $<BUILD_INTERFACE:${GIMPUI_INCLUDE_DIRS}>
    $<BUILD_INTERFACE:${GEGL_INCLUDE_DIRS}>
    $<BUILD_INTERFACE:${BABL_INCLUDE_DIRS}>
    $<BUILD_INTERFACE:${GTK3_INCLUDE_DIRS}>
)


add_library(CompositeLib STATIC
    composite/object_search.cpp
)
target_link_libraries(CompositeLib PUBLIC
    ProceduresLib
)
target_include_directories(ProceduresLib PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/composite/include/>
)


add_executable(PhotoContrast main.cpp)
set_target_properties(PhotoContrast PROPERTIES
    SUFFIX ".exe"
    PREFIX ""
)

target_link_libraries(PhotoContrast PRIVATE
    CompositeLib
)
