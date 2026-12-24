cmake_minimum_required(VERSION 3.16)
# Shared hub pin map, audio output and sample store live in hub/components
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../components")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Other block sizes, for comparison only. Without these options the build uses the
# design values (3 x 64 frames, 8500 us). Use a separate build folder, for example:
#   idf.py -B build_6x32 -DBLOCK_FRAMES=32 -DDMA_BUFFERS=6 -DFIXED_DELAY_US=7800 build
# FIXED_DELAY_US = 2600 (poll and read) + one block + the DMA ring + 100 margin.
if(BLOCK_FRAMES)
    idf_build_set_property(COMPILE_DEFINITIONS "AUDIO_BLOCK_FRAMES=${BLOCK_FRAMES}" APPEND)
endif()
if(DMA_BUFFERS)
    idf_build_set_property(COMPILE_DEFINITIONS "AUDIO_DMA_BUFFERS=${DMA_BUFFERS}" APPEND)
endif()
if(FIXED_DELAY_US)
    idf_build_set_property(COMPILE_DEFINITIONS "MIXER_FIXED_DELAY_US=${FIXED_DELAY_US}" APPEND)
endif()

project(b05_render_timing)

# "idf.py flash" also writes the note samples into the "samples" partition,
# if samples/samples.bin is present. Copy it from the SASS-E pipeline's out/ folder.
set(SAMPLES_BIN "${CMAKE_CURRENT_LIST_DIR}/samples/samples.bin")
if(EXISTS "${SAMPLES_BIN}")
    esptool_py_flash_to_partition(flash "samples" "${SAMPLES_BIN}")
else()
    message(WARNING "samples/samples.bin not found: notes will not be flashed")
endif()
