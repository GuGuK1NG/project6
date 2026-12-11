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

# 生成 build/compile_commands.json，VS Code / clangd 直接可用
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 警告即失败，别用 -w 绕过
add_compile_options(-Wall -Wextra -Werror)

# ============================================================
# 库：显示层 + 绘制层 + 字体层（不含 main）
#   display/  设备管理
#   draw/     绘制原语
#   font/     字符 -> 位图（不碰显存）
# 新增 .c 文件不用改这里：GLOB + CONFIGURE_DEPENDS
# ============================================================
file(GLOB DISPLAY_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/display/*.c)
file(GLOB DRAW_SRCS    CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/draw/*.c)
file(GLOB FONT_SRCS    CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/font/*.c)
file(GLOB INPUT_SRCS    CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/input/*.c)
file(GLOB UI_SRCS    CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ui/*.c)
add_library(project6_lib STATIC ${DISPLAY_SRCS} ${DRAW_SRCS} ${FONT_SRCS} ${INPUT_SRCS} ${UI_SRCS})

# PUBLIC：链接这个库的目标自动继承这些头文件搜索路径
target_include_directories(project6_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/display/include
        ${CMAKE_CURRENT_SOURCE_DIR}/display
        ${CMAKE_CURRENT_SOURCE_DIR}/draw
        ${CMAKE_CURRENT_SOURCE_DIR}/font
        ${CMAKE_CURRENT_SOURCE_DIR}/input
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

# ============================================================
# 应用：组合根
# ============================================================
add_executable(app app/main.c
    font/font_8x16.h
    input/input_manager.h
    input/touch_screen.h
    ui/ui.h
    ui/text.h
    ui/button.h
)
target_link_libraries(app PRIVATE project6_lib)

# ============================================================
# 单元测试
#   ctest --test-dir build --output-on-failure
# ============================================================
file(GLOB TEST_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/unittest/*.c)

add_executable(unittest ${TEST_SRCS})
target_link_libraries(unittest PRIVATE project6_lib)

enable_testing()
add_test(NAME unit COMMAND unittest)
