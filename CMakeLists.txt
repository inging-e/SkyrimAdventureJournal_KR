cmake_minimum_required(VERSION 3.21)

project(
    SkyrimAdventureJournal
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG/cmake")

add_subdirectory(extern/CommonLibSSE-NG EXCLUDE_FROM_ALL)

include(CommonLibSSE)

add_commonlibsse_plugin(${PROJECT_NAME}
    AUTHOR "SkyrimAdventureJournal"
    SOURCES
        src/main.cpp
        src/Paths.cpp
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
set_source_files_properties(src/Paths.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
target_link_libraries(${PROJECT_NAME} PRIVATE Shell32 User32 Ole32)
