include(FetchContent)

cmake_minimum_required(VERSION 3.20)

project("SDL_Game" LANGUAGES C CXX)

# ============================================================
# SDL3
# ============================================================

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(ext/SDL EXCLUDE_FROM_ALL)


# ============================================================
# SDL3_image
# ============================================================

set(SDLIMAGE_VENDORED ON CACHE BOOL "" FORCE)
set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)

set(SDLIMAGE_PNG ON CACHE BOOL "" FORCE)
set(SDLIMAGE_PNG_LIBPNG OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JPG ON CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)

add_subdirectory(ext/SDL_image EXCLUDE_FROM_ALL)


# ============================================================
# SDL3_mixer
# ============================================================

set(SDLMIXER_VENDORED ON CACHE BOOL "" FORCE)
set(SDLMIXER_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDLMIXER_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(ext/SDL_mixer EXCLUDE_FROM_ALL)


# ============================================================
# Assimp
# ============================================================

include(FetchContent)

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.3.1
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(assimp)

# --- Main Game ---
add_executable(SDL_Game 
    "src/engine/Components/TransformComponent.h" 
    "src/engine/Components/RenderComponent.h"
    "src/engine/Components/CollisionComponent.h"
    "src/Main.cpp" 
    "src/Application.h" 
    "src/Application.cpp"
    "src/engine/GameState.h" "src/Resources.h" "src/Resources.cpp" "src/engine/SDLState.h" "src/engine/Systems/RenderSystem.cpp" "src/engine/Systems/RenderSystem.h" "src/engine/Systems/MovementSystem.h" "src/engine/Systems/MovementSystem.cpp" "src/engine/Components/PhysicsComponent.h" "src/engine/Systems/CollisionSystem.h" "src/engine/Systems/CollisionSystem.cpp"      "src/engine/Components/HealthComponent.h" "src/engine/Systems/LifetimeSystem.h" "src/engine/Systems/LifetimeSystem.cpp" "src/engine/Components/LifetimeComponent.h" "src/engine/Components/TagComponent.h"   "src/engine/ECS.h"
 "src/engine/MathUtils.h"   "src/engine/Mesh/Mesh.h" "src/engine/Mesh/ModelLoader.h" "src/engine/Renderer3D.h"   "src/engine/Systems/AISystem.h" "src/engine/Systems/AISystem.cpp")

if(CMAKE_VERSION VERSION_GREATER 3.12)
    set_property(TARGET SDL_Game PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(SDL_Game PRIVATE 
    SDL3::SDL3 
    SDL3_image::SDL3_image 
    SDL3_mixer::SDL3_mixer
    assimp::assimp 
)

target_include_directories(SDL_Game PRIVATE "ext/")
target_include_directories(SDL_Game PRIVATE "engine/")
target_include_directories(SDL_Game PRIVATE "ext/glm/")

# --- Catch2 Setup ---
add_library(Catch2 STATIC ext/catch2/catch_amalgamated.cpp "src/engine/MathUtils.h")
target_include_directories(Catch2 PUBLIC ext/catch2)

# --- Test Executable ---
add_executable(ECS_Tests
    tests/ECS_Tests.cpp
    src/engine/ECS.h
 "src/engine/MathUtils.h")

if(CMAKE_VERSION VERSION_GREATER 3.12)
    set_property(TARGET ECS_Tests PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(ECS_Tests PRIVATE Catch2 SDL3::SDL3 SDL3_image::SDL3_image SDL3_mixer::SDL3_mixer)
target_include_directories(ECS_Tests PRIVATE "src/")
target_include_directories(ECS_Tests PRIVATE "src/engine/")
target_include_directories(ECS_Tests PRIVATE "ext/")
target_include_directories(ECS_Tests PRIVATE "ext/glm/")

# Find the DirectX Shader Compiler (dxc.exe)
find_program(DXC_EXECUTABLE 
    NAMES dxc dxc.exe
    HINTS 
        "$ENV{WindowsSdkDir}/bin/$ENV{WindowsSDKVersion}/x64"
        "$ENV{VULKAN_SDK}/bin"
    DOC "DirectX Shader Compiler"
)

if(NOT DXC_EXECUTABLE)
    message(FATAL_ERROR "DXC compiler not found! Please install the Windows SDK or Vulkan SDK.")
endif()
message(STATUS "Found DXC: ${DXC_EXECUTABLE}")

function(add_hlsl_shader TARGET_NAME SHADER_SOURCE ENTRY_POINT SHADER_MODEL)
    get_filename_component(SHADER_NAME ${SHADER_SOURCE} NAME_WE)
    set(OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    set(OUTPUT_FILE "${OUTPUT_DIR}/${SHADER_NAME}.dxil")

    file(MAKE_DIRECTORY ${OUTPUT_DIR})

    add_custom_command(
        OUTPUT ${OUTPUT_FILE}
        COMMAND ${DXC_EXECUTABLE} 
            -T ${SHADER_MODEL} 
            -E ${ENTRY_POINT} 
            -Fo ${OUTPUT_FILE} 
            ${SHADER_SOURCE}
        DEPENDS ${SHADER_SOURCE}
        COMMENT "Compiling Shader: ${SHADER_NAME} -> ${OUTPUT_FILE}"
        VERBATIM
    )
    add_custom_target(${TARGET_NAME}_${SHADER_NAME}_Shader DEPENDS ${OUTPUT_FILE})
    add_dependencies(${TARGET_NAME} ${TARGET_NAME}_${SHADER_NAME}_Shader)
endfunction()

add_hlsl_shader(SDL_Game "${CMAKE_SOURCE_DIR}/shaders/vertex.hlsl" "main" "vs_6_0")
add_hlsl_shader(SDL_Game "${CMAKE_SOURCE_DIR}/shaders/pixel.hlsl" "main" "ps_6_0")

# Copy SDL DLLs to the executable directory after building
if(WIN32)
    add_custom_command(TARGET SDL_Game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:SDL_Game>
            $<TARGET_FILE_DIR:SDL_Game>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying SDL DLLs to output directory"
    )
endif()

# --- Asset handling ---
add_custom_command(TARGET SDL_Game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:SDL_Game>/data"
    COMMENT "Copying data/ next to executable"
)

set_property(TARGET SDL_Game PROPERTY
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:SDL_Game>")