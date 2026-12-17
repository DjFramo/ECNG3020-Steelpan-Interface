cmake_minimum_required(VERSION 3.16)
# Shared hub pin map and helpers live in hub/components
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../components")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(b01_board_alive)
