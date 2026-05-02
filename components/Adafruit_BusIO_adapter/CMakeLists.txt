cmake_minimum_required(VERSION 3.5)

set(LIB_ROOT "../../dependencies/Adafruit_BusIO")

file(GLOB_RECURSE SOURCES "${LIB_ROOT}/*.cpp" "${LIB_ROOT}/*.c")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS "${LIB_ROOT}"
    REQUIRES espressif__arduino-esp32
)

project(Adafruit_BusIO_adapter)
