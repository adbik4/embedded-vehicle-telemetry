cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED ENV{ST_PATH} OR "$ENV{ST_PATH}" STREQUAL "")
    message(WARNING "Environment variable ST_PATH is not set") 
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
set(CMAKE_PROJECT_NAME embedded-vehicle-telemetry)
project(${CMAKE_PROJECT_NAME} LANGUAGES C CXX ASM)
message("Build type: " ${CMAKE_BUILD_TYPE})

# Fetch Content from github
include(FetchContent)
FetchContent_Declare(
  etl
  GIT_REPOSITORY https://github.com/ETLCPP/etl
  GIT_TAG        20.49.0
)

FetchContent_Declare(
  flashdb
  GIT_REPOSITORY https://github.com/armink/FlashDB
  GIT_TAG        2.2.0
)

FetchContent_MakeAvailable(etl)
FetchContent_MakeAvailable(flashdb)

# FlashDB 2.2.0 does not define a top-level CMake target.
add_library(flashdb STATIC
    ${flashdb_SOURCE_DIR}/src/fdb.c
    ${flashdb_SOURCE_DIR}/src/fdb_file.c
    ${flashdb_SOURCE_DIR}/src/fdb_tsdb.c
    ${flashdb_SOURCE_DIR}/src/fdb_utils.c
    ${flashdb_SOURCE_DIR}/port/fal/src/fal_flash.c
    ${flashdb_SOURCE_DIR}/port/fal/src/fal_partition.c
    ${flashdb_SOURCE_DIR}/port/fal/src/fal_rtt.c
    ${flashdb_SOURCE_DIR}/port/fal/src/fal.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/App/fal_stm32u3_port.c
)

target_include_directories(flashdb PUBLIC
    ${flashdb_SOURCE_DIR}/inc
    ${flashdb_SOURCE_DIR}/port/fal/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Inc/App
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32U3xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32U3xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Include
)

target_compile_definitions(flashdb PRIVATE USE_HAL_DRIVER STM32U3C5xx)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Add feature libraries
add_subdirectory(EPD)
add_subdirectory(Core)
add_subdirectory(L76X)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
PRIVATE
    stm32cubemx
    telemetry_app_lib
    epd_lib
    l76x_lib
    etl::etl
)

target_link_options(${PROJECT_NAME} PRIVATE
    "-u"
    "_printf_float"
)

set(TEST_BUILD_DIR "${CMAKE_BINARY_DIR}/Gtest")

option(ENABLE_UNIT_TESTS "Build and run native unit tests with the firmware" ON)

if(ENABLE_UNIT_TESTS)
    add_custom_target(run_unit_tests
        COMMAND cmake
            -S "${CMAKE_SOURCE_DIR}/Tests"
            -B "${TEST_BUILD_DIR}"
            -DCMAKE_BUILD_TYPE=Debug

        COMMAND cmake
            --build "${TEST_BUILD_DIR}"
            --config Debug

        COMMAND ${CMAKE_CTEST_COMMAND}
            --test-dir "${TEST_BUILD_DIR}"
            -C Debug
            --output-on-failure

        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building and running native unit tests"
    )

    add_dependencies(${CMAKE_PROJECT_NAME} run_unit_tests)
endif()