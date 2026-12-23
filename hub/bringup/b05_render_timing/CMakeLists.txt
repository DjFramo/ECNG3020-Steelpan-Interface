cmake_minimum_required(VERSION 3.16)
# Shared hub pin map, audio output and sample store live in hub/components
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../components")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(b05_render_timing)

# "idf.py flash" also writes the note samples into the "samples" partition,
# if samples/samples.bin is present. Copy it from the SASS-E pipeline's out/ folder.
set(SAMPLES_BIN "${CMAKE_CURRENT_LIST_DIR}/samples/samples.bin")
if(EXISTS "${SAMPLES_BIN}")
    esptool_py_flash_to_partition(flash "samples" "${SAMPLES_BIN}")
else()
    message(WARNING "samples/samples.bin not found: notes will not be flashed")
endif()
