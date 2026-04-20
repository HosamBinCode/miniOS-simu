cmake_minimum_required(VERSION 3.15)
project(mini_os_GUI_Simu)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Silence OpenGL GLVND warning
cmake_policy(SET CMP0072 NEW)

# ── ImGui (vendored) ─────────────────────────────────────────────────────────
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/vendor/imgui)
set(IMGUI_SOURCES
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# ── Project sources ──────────────────────────────────────────────────────────
set(SOURCES
        src/main.cpp
        src/App.cpp
        src/modules/ProcessThread.cpp
        src/modules/cpu/CPUScheduling.cpp
        src/modules/sync/Synchronization.cpp
        src/modules/deadlock/Deadlock.cpp
        src/modules/fs/FileSystem.cpp
        src/modules/memory/MemoryMgmt.cpp
        src/modules/vm/VirtualMemory.cpp
)

set(HEADERS
        src/App.h
        src/Theme.h
        src/modules/ProcessThread.h
        src/modules/cpu/CPUScheduling.h
        src/modules/sync/Synchronization.h
        src/modules/deadlock/Deadlock.h
        src/modules/fs/FileSystem.h
        src/modules/memory/MemoryMgmt.h
        src/modules/vm/VirtualMemory.h
        src/modules/io/IOSystem.h
)

# ── Executable ───────────────────────────────────────────────────────────────
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${IMGUI_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
        ${CMAKE_SOURCE_DIR}/src
)

# ── OpenGL & GLFW (Fedora / Linux) ───────────────────────────────────────────
find_package(OpenGL REQUIRED)

find_library(GLFW_LIBRARY NAMES glfw glfw3 PATHS /usr/lib64 /usr/lib /usr/local/lib REQUIRED)
find_path(GLFW_INCLUDE_DIR NAMES GLFW/glfw3.h PATHS /usr/include /usr/local/include REQUIRED)

target_link_libraries(${PROJECT_NAME}
        ${GLFW_LIBRARY}
        ${OPENGL_LIBRARIES}
        dl
)

target_include_directories(${PROJECT_NAME} PRIVATE ${GLFW_INCLUDE_DIR})

# ── Compiler warnings ────────────────────────────────────────────────────────
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W3)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()