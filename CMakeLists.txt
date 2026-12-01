cmake_minimum_required(VERSION 3.16)
project(dsp_fx LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(synth src/main.cpp)

target_include_directories(synth PRIVATE
    third_party/miniaudio
    include
)

target_compile_options(synth PRIVATE -Wall -Wextra)

if(APPLE)
    target_link_libraries(synth PRIVATE
        "-framework CoreFoundation"
        "-framework CoreAudio"
        "-framework AudioToolbox"
    )
endif()