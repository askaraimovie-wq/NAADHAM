cmake_minimum_required(VERSION 3.15)
project(N6_NAADHAM VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MINGW)
  set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
  set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
endif()

add_subdirectory(dpf)

dpf_add_plugin(N6_NAADHAM
  TARGETS vst3
  UI_TYPE opengl
  FILES_DSP
    NaadhamPlugin.cpp
  FILES_UI
    NaadhamUI.cpp
)

target_include_directories(N6_NAADHAM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(N6_NAADHAM PUBLIC NOMINMAX)

if(MINGW AND TARGET N6_NAADHAM-vst3)
  target_link_options(N6_NAADHAM-vst3 PRIVATE
    -static
    -static-libgcc
    -static-libstdc++
  )
endif()
