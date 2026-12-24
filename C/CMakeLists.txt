cmake_minimum_required(VERSION 3.31)
project(Game C CXX)

set(CMAKE_C_STANDARD 11)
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

# Volk
FetchContent_Declare(
    volk
    GIT_REPOSITORY https://github.com/zeux/volk.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(volk)

# stb
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master
)
FetchContent_MakeAvailable(stb)

# cglm
FetchContent_Declare(
    cglm
    GIT_REPOSITORY https://github.com/recp/cglm.git
    GIT_TAG master
)
FetchContent_MakeAvailable(cglm)

# ImGui
# FetchContent_Declare(
#     imgui
#     GIT_REPOSITORY https://github.com/ocornut/imgui.git
#     GIT_TAG v1.93.1
# )
# FetchContent_MakeAvailable(imgui)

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
    src/main.c

    Engine/Buffers/AllocatedBuffer.c
    Engine/Buffers/Buffers.c
    Engine/Core/Camera.c
    Engine/Core/DescriptorSet.c
    Engine/Core/Shader.c
    Engine/Core/VulkanCore.c
    Engine/Core/VulkanEngine.c
    Engine/Core/Window.c
    Engine/Effects/Shadow.c
    Engine/Environment/Skybox.c
    Engine/Environment/Sun.c
    Engine/Objects/Model.c
    Engine/Textures/Texture.c

    Engine/vma_impl.cpp
)

# add_library(imgui STATIC
#     ${imgui_SOURCE_DIR}/imgui.cpp
#     ${imgui_SOURCE_DIR}/imgui_draw.cpp
#     ${imgui_SOURCE_DIR}/imgui_tables.cpp
#     ${imgui_SOURCE_DIR}/imgui_widgets.cpp
#     ${imgui_SOURCE_DIR}/imgui_demo.cpp
#     ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
#     ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
# )

# target_include_directories(imgui PUBLIC
#     ${imgui_SOURCE_DIR}
#     ${imgui_SOURCE_DIR}/backends
# )

# target_include_directories(imgui PRIVATE ${volk_SOURCE_DIR})
# target_link_libraries(imgui PUBLIC glfw Vulkan::Vulkan)

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Engine)
target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/deps/include)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE VK_NO_PROTOTYPES)
# target_compile_definitions(imgui PRIVATE IMGUI_IMPL_VULKAN_USE_VOLK)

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
    # imgui 
    assimp
    cglm
    glfw 
    ${SHADERC_LIBRARIES} 
    volk 
)
