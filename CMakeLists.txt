cmake_minimum_required(VERSION 3.16)

project(project6 C)

# ============================================================
# 全局编译选项
# ============================================================
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Wall -Wextra -Werror)

# ============================================================
# 库：显示 + 绘制 + 字体 + 输入 + UI
# 新增 .c 文件不用改这里：GLOB + CONFIGURE_DEPENDS
# ============================================================
file(GLOB DISPLAY_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/display/*.c)
file(GLOB DRAW_SRCS    CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/draw/*.c)
file(GLOB FONT_SRCS    CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/font/*.c)
file(GLOB INPUT_SRCS   CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/input/*.c)
file(GLOB UI_SRCS      CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ui/*.c)
file(GLOB PAGE_SRCS      CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/page/*.c)

add_library(project6_lib STATIC
    ${DISPLAY_SRCS} ${DRAW_SRCS} ${FONT_SRCS} ${INPUT_SRCS} ${UI_SRCS} ${PAGE_SRCS})

# ============================================================
# freetype：中文显示
#   本机：/usr/include/freetype2 + libfreetype
#   交叉：buildroot sysroot 里的同名路径
# ============================================================
find_path(FREETYPE_INCLUDE_DIR NAMES ft2build.h PATH_SUFFIXES freetype2)
find_library(FREETYPE_LIBRARY NAMES freetype)

if(NOT FREETYPE_INCLUDE_DIR OR NOT FREETYPE_LIBRARY)
    message(FATAL_ERROR
        "找不到 freetype。本机请安装 libfreetype-dev；"
        "交叉编译请确认 sysroot 里有 freetype2 头文件和 libfreetype.so")
endif()

target_include_directories(project6_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/display
        ${CMAKE_CURRENT_SOURCE_DIR}/draw
        ${CMAKE_CURRENT_SOURCE_DIR}/font
        ${CMAKE_CURRENT_SOURCE_DIR}/input
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
        ${CMAKE_CURRENT_SOURCE_DIR}/page
        ${FREETYPE_INCLUDE_DIR}
)

target_link_libraries(project6_lib PUBLIC ${FREETYPE_LIBRARY})

# ============================================================
# 应用
# ============================================================
add_executable(app app/main.c
    page/page_manager.h
    include/app_state.h
    page/pages.h)
target_link_libraries(app PRIVATE project6_lib)

# ============================================================
# 单元测试
# ============================================================
file(GLOB TEST_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/unittest/*.c)

add_executable(unittest ${TEST_SRCS})
target_link_libraries(unittest PRIVATE project6_lib)

enable_testing()
add_test(NAME unit COMMAND unittest)
