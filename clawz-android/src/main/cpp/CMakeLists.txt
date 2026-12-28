cmake_minimum_required(VERSION 3.22.1)
project(clawz_android LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CLAWZ_CORE_SOURCES
    core/feature_catalog.cpp
    core/config_store.cpp
    core/input_router.cpp
)

if(ANDROID)
    add_library(clawz_android SHARED
        ${CLAWZ_CORE_SOURCES}
        android/android_entry.cpp
        android/game_probe.cpp
    )
    target_include_directories(clawz_android PRIVATE core android)
    target_compile_options(clawz_android PRIVATE
        -Wall -Wextra -Wpedantic -Werror=return-type
        -fvisibility=hidden
    )
    find_library(android-log log REQUIRED)
    find_library(android-lib android REQUIRED)
    find_library(android-dl dl REQUIRED)
    target_link_libraries(clawz_android PRIVATE ${android-log} ${android-lib} ${android-dl})
else()
    message(STATUS "Non-Android build: compiling portable core smoke tests only")
    add_library(clawz_core STATIC ${CLAWZ_CORE_SOURCES})
    target_include_directories(clawz_core PUBLIC core)
    target_compile_options(clawz_core PRIVATE -Wall -Wextra -Wpedantic -Werror=return-type)
    add_executable(clawz_core_smoke_test ../../../../tests/core_smoke_test.cpp)
    target_link_libraries(clawz_core_smoke_test PRIVATE clawz_core)
    enable_testing()
    add_test(NAME clawz_core_smoke_test COMMAND clawz_core_smoke_test)
endif()
