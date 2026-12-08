# For more information about build system see
# https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html
# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    ${CMAKE_CURRENT_LIST_DIR}/components/BSP
    # 直接指定到具体的组件文件夹，而不是它的父文件夹
    ${CMAKE_CURRENT_LIST_DIR}/components/Middlewares/AUDIO
    ${CMAKE_CURRENT_LIST_DIR}/components/Middlewares/MYFATFS 
    # 如果你还有其他在 Middlewares 里的组件，也这样加进来
)

add_compile_options(-fdiagnostics-color=always)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ai_who)