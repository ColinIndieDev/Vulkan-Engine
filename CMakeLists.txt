cmake_minimum_required(VERSION 3.31)
project(Game C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0 -fno-omit-frame-pointer)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g -O0)
    add_link_options(-fsanitize=address,undefined)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Dev")
    add_compile_options(-g -O2 -DNDEBUG)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-g -O3 -DNDEBUG)
endif()

include(FetchContent)

# Volk & VMA
FetchContent_Declare(
    volk
    GIT_REPOSITORY https://github.com/zeux/volk.git
    GIT_TAG        master
)
FetchContent_Declare(
    vma
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(volk vma)

# STB
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master
)
FetchContent_MakeAvailable(stb)

# ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.1
)
FetchContent_MakeAvailable(imgui)

# Assimp
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG master
)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)

# Disable Minizip
set(ASSIMP_BUILD_MINIZIP OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(assimp)

add_executable(${CMAKE_PROJECT_NAME}
    src/main.cpp

    src/Engine/Buffers/AllocatedBuffer.cpp
    src/Engine/Buffers/Buffers.cpp
    src/Engine/Core/Camera3D.cpp
    src/Engine/Core/Shader.cpp
    src/Engine/Core/VulkanCore.cpp
    src/Engine/Core/VulkanEngine.cpp
    src/Engine/Core/Window.cpp
    src/Engine/Environment/Skybox.cpp
    src/Engine/Environment/Sun.cpp
    src/Engine/Objects/Model.cpp
    src/Engine/Textures/Texture.cpp
    src/Engine/Textures/TextureDescriptorSet.cpp
)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_include_directories(imgui PRIVATE ${volk_SOURCE_DIR})
target_link_libraries(imgui PUBLIC glfw Vulkan::Vulkan)

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/Engine)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE VK_NO_PROTOTYPES)
target_compile_definitions(imgui PRIVATE IMGUI_IMPL_VULKAN_USE_VOLK)

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(Vulkan REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SHADERC REQUIRED shaderc)

target_include_directories(${PROJECT_NAME} PRIVATE ${SHADERC_INCLUDE_DIRS})
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${stb_SOURCE_DIR})
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE 
    Threads::Threads 
    Vulkan::Vulkan 
    imgui 
    assimp
    glfw 
    ${SHADERC_LIBRARIES} 
    volk 
    VulkanMemoryAllocator
)
