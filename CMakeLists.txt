cmake_minimum_required(VERSION 3.15)
project(N6_NAADHAM VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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

if(MINGW)
  target_link_libraries(N6_NAADHAM PUBLIC
    -static-libgcc
    -static-libstdc++
    -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic
  )
endif()
