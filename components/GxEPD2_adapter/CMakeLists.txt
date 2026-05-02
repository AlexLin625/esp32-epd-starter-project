cmake_minimum_required(VERSION 3.5)

# 这是一个 "Wrapper Component" (适配器组件)
# 它的作用是将 GxEPD2 (作为一个纯净的 git submodule) 桥接到 ESP-IDF 构建系统中。
# 这样你可以在保持 components/GxEPD2 与上游仓库完全同步的同时，
# 拥有自定义的构建配置。

# 指向 submodule 的路径
set(GXEPD2_ROOT "../../dependencies/GxEPD2")

# 递归查找源文件
file(GLOB_RECURSE GXEPD2_SOURCES "${GXEPD2_ROOT}/src/*.cpp")

idf_component_register(
    SRCS ${GXEPD2_SOURCES}
    INCLUDE_DIRS "${GXEPD2_ROOT}/src"
    # 这里声明依赖
    REQUIRES espressif__arduino-esp32 Adafruit_GFX_Library_adapter
)

project(GxEPD2_adapter)
