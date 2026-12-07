# PC simulator: builds the real UI + app + core against LVGL and renders
# screenshots of each screen to PNG-ready PPM files. No window needed.
#   cmake -S sim -B build/sim -DLVGL_DIR=/path/to/lvgl && cmake --build build/sim -j
#   ./build/sim/flora_sim out_dir
cmake_minimum_required(VERSION 3.16)
project(flora_sim C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(FW ${CMAKE_CURRENT_SOURCE_DIR}/..)
if(NOT LVGL_DIR)
  set(LVGL_DIR ${FW}/.pio/libdeps/waveshare_s3_28/lvgl)
endif()

file(GLOB_RECURSE LVGL_SRC ${LVGL_DIR}/src/*.c)
add_library(lvgl STATIC ${LVGL_SRC})
target_include_directories(lvgl PUBLIC ${LVGL_DIR} ${FW}/include)
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)

file(GLOB CORE_SRC ${FW}/src/core/*.cpp)
file(GLOB UI_SRC ${FW}/src/ui/*.cpp ${FW}/src/ui/assets/*.c ${FW}/src/ui/assets/img/*.c
     ${FW}/src/ui/assets/fonts/*.c ${FW}/src/ui/assets/sounds/*.c)
file(GLOB APP_SRC ${FW}/src/app/*.cpp)
add_executable(flora_sim sim_main.cpp ${CORE_SRC} ${UI_SRC} ${APP_SRC})
target_include_directories(flora_sim PRIVATE ${FW}/src ${FW}/src/ui/assets)
target_link_libraries(flora_sim lvgl)
target_compile_options(flora_sim PRIVATE -Wall -Wextra)
