cmake_minimum_required(VERSION 4.4)
include(FetchContent)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# project variables
set(PROJECT "fluffy_fox")
set(LIB "fluffy_fox_lib")
set(BIN "fluffy_fox")
set(MAIN "src/main.cpp")
set(SRC_DIR "src")
set(TEST_DIR "test")
set(INCLUDE_DIR "include")
set(THIRD_PARTY_DIR "third_party")
set(SHADER_DIR "shaders")
set(SLANGC_EXECUTABLE "/home/luna/Documents/binaries/vulkan_lunarg_sdk/x86_64/bin/slangc")

# project settings and files
option(BUILD_TESTS "Build tests" OFF)
option(VALIDATION_LAYERS "Vulkan Validation Layers" OFF)

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${SRC_DIR})
set(TEST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${TEST_DIR})

project(${PROJECT})

find_package (Vulkan REQUIRED)

file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS ${SRC_DIR}/*.cpp)
list(FILTER SRC_FILES EXCLUDE REGEX ".*${MAIN}$")
file(GLOB_RECURSE INCLUDE_FILES CONFIGURE_DEPENDS ${INCLUDE_DIR}/*.hpp)
add_library(${LIB} STATIC ${SRC_FILES} ${INCLUDE_FILES})
set_target_properties(${LIB} PROPERTIES LINKER_LANGUAGE CXX)

target_include_directories(${LIB} PUBLIC ${INCLUDE_DIR})

target_compile_definitions(${LIB} PUBLIC $<$<CONFIG:Debug>:DEBUG>)

set(BUILD_SHARED_LIBS OFF)

# library options
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(SLANG_ENABLE_GFX OFF CACHE BOOL "" FORCE)
set(SLANG_ENABLE_SLANG_RHI OFF CACHE BOOL "" FORCE)
set(SLANG_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(SLANG_ENABLE_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SLANG_SLANG_LLVM_FLAVOR DISABLE CACHE STRING "" FORCE)

set(EVENT__LIBRARY_TYPE "STATIC" CACHE STRING "" FORCE)

if (VALIDATION_LAYERS)
	target_compile_definitions(${LIB} PRIVATE
		VALIDATION_LAYERS=1
	)
endif()

target_compile_definitions(${LIB} PRIVATE
	GLM_FORCE_DEPTH_ZERO_TO_ONE=1
	GLFW_INCLUDE_VULKAN=1
)

target_compile_definitions(${LIB} PUBLIC
	VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
)

# libraries

cmake_diagnostic(PUSH)
cmake_diagnostic(SET CMD_AUTHOR IGNORE)
cmake_diagnostic(SET CMD_DEPRECATED IGNORE)
set(CMAKE_WARN_DEPRECATED OFF)
add_subdirectory(${THIRD_PARTY_DIR}/glfw)
add_subdirectory(${THIRD_PARTY_DIR}/spdlog)
add_subdirectory(${THIRD_PARTY_DIR}/glm)
add_subdirectory(${THIRD_PARTY_DIR}/fluff)
add_subdirectory(${THIRD_PARTY_DIR}/freetype)
add_subdirectory(${THIRD_PARTY_DIR}/harfbuzz)
unset(CMAKE_WARN_DEPRECATED)
cmake_diagnostic(POP)

add_library(stb INTERFACE)
target_include_directories(stb INTERFACE ${THIRD_PARTY_DIR}/stb)

add_library(tinyobjloader INTERFACE)
target_include_directories(tinyobjloader INTERFACE ${THIRD_PARTY_DIR}/tinyobjloader)

add_library(tinygltf INTERFACE)
target_include_directories(tinygltf INTERFACE ${THIRD_PARTY_DIR}/tinygltf)

add_library(spirv_reflect STATIC
	${THIRD_PARTY_DIR}/spirv_reflect/spirv_reflect.c
	${THIRD_PARTY_DIR}/spirv_reflect/spirv_reflect.h
)
target_include_directories(spirv_reflect PUBLIC ${THIRD_PARTY_DIR}/spirv_reflect)
# add definitions for spirv
target_compile_definitions(spirv_reflect PUBLIC SPIRV_REFLECT_USE_SYSTEM_SPIRV_H)
target_include_directories(spirv_reflect PRIVATE ${THIRD_PARTY_DIR}/spirv_headers/include)

set(SLANG_VERSION 2026.24.2)
if(WIN32)
    set(SLANG_PLATFORM windows-x86_64)
elseif(UNIX AND NOT APPLE)
    set(SLANG_PLATFORM linux-x86_64)
else()
    message(FATAL_ERROR "Add the Slang package name for this platform")
endif()

set(SLANG_NAME slang-${SLANG_VERSION}-${SLANG_PLATFORM})
set(SLANG_DIR_PATH ${CMAKE_SOURCE_DIR}/${THIRD_PARTY_DIR}/slang_bin)

FetchContent_Declare(slang_bin
	URL https://github.com/shader-slang/slang/releases/download/v${SLANG_VERSION}/${SLANG_NAME}.zip
	SOURCE_DIR ${SLANG_DIR_PATH}
)
FetchContent_MakeAvailable(slang_bin)

find_package(slang REQUIRED PATHS ${SLANG_DIR_PATH} NO_DEFAULT_PATH)

if(WIN32) # does this even work?
    add_custom_command(TARGET your_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${SLANG_DIR_PATH}/bin $<TARGET_FILE_DIR:your_app>)
endif()

target_link_libraries(${LIB} PUBLIC
	pthread
	Vulkan::Vulkan
	glfw
	spdlog
	stb
	tinyobjloader
	tinygltf
	fluff
	slang::slang
	freetype
	harfbuzz
	spirv_reflect
)


# shaders

# function (add_slang_shader_target TARGET)
# 	cmake_parse_arguments ("SHADER" "" "" "SOURCES" ${ARGN})
# 	set(SHADERS_DIR ${CMAKE_CURRENT_LIST_DIR}/shaders)
# 	set(ENTRY_POINTS -entry vert_main -entry frag_main)
# 	add_custom_command (
# 		OUTPUT ${SHADERS_DIR}
# 		COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADERS_DIR}
# 	)
# 	add_custom_command (
# 		OUTPUT ${SHADERS_DIR}/slang.spv
# 		COMMAND ${SLANGC_EXECUTABLE} ${SHADER_SOURCES} -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name ${ENTRY_POINTS} -o slang.spv
# 		WORKING_DIRECTORY ${SHADERS_DIR}
# 		DEPENDS ${SHADERS_DIR} ${SHADER_SOURCES}
# 		COMMENT "Compiling Slang Shaders"
# 		VERBATIM
# 	)
# 	add_custom_target(${TARGET} DEPENDS ${SHADERS_DIR}/slang.spv)
# endfunction()

# file(GLOB_RECURSE SHADER_SLANG_SOURCES CONFIGURE_DEPENDS ${SHADER_DIR}/*.slang)
# add_slang_shader_target(SHADERS SOURCES ${SHADER_SLANG_SOURCES})
# add_dependencies(${LIB} SHADERS)

target_compile_options(${LIB} PRIVATE
	-Wall
	-Wextra
	-Wpedantic
	-O0
)

# executable
add_executable(${BIN} ${MAIN} ${SHADERS})

target_link_libraries(${BIN} PUBLIC ${LIB})

target_compile_options(${BIN} PRIVATE
	-Wall
	-Wextra
	-Wpedantic
	-O0
)

# tests
if (BUILD_TESTS)
	add_executable(${BIN}_test ${TEST_MAIN})
	target_link_libraries(${BIN}_test PUBLIC ${LIB})

	target_compile_definitions(${BIN}_test PRIVATE DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN)

	add_subdirectory(lib/doctest)
	target_link_libraries(${BIN}_test PUBLIC
		doctest
	)

	file(GLOB_RECURSE TEST_FILES CONFIGURE_DEPENDS ${TEST_DIR}/*.cpp)
	target_sources(${BIN}_test PRIVATE ${TEST_FILES})
endif (BUILD_TESTS)

