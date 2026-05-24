cmake_minimum_required(VERSION 3.10)
project(RecognizingBarcode LANGUAGES CXX)


add_library(UtilitiesLib INTERFACE)
target_include_directories(UtilitiesLib INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utilities/include/>
)


add_library(ProceduresLib STATIC
    procedures/grayscale.cpp
    procedures/ScharrOperator.cpp
    procedures/contrastMatrixAnalyzer.cpp
    procedures/barCode.cpp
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


add_executable(RecognizingBarcode main.cpp)
set_target_properties(RecognizingBarcode PROPERTIES
    SUFFIX ".exe"
    PREFIX ""
)

target_link_libraries(RecognizingBarcode PRIVATE
    ProceduresLib
)

# Копировать после сборки
add_custom_command(TARGET RecognizingBarcode POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:RecognizingBarcode>
        "C:/msys64/mingw64/lib/gimp/3.0/plug-ins/RecognizingBarcode/RecognizingBarcode.exe"
    COMMENT "Copying the RecognizingBarcode.exe to the target folder"
)
