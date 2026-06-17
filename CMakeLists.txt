cmake_minimum_required(VERSION 3.10)
project(iot-sdk VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

# Options
option(BUILD_EXAMPLES "Build example programs" ON)
option(USE_MBEDTLS "Enable mbedTLS support" ON)
option(USE_ZLIB "Enable zlib support" ON)

# Third-party library paths
set(THIRDPARTY_DIR "" CACHE PATH "Path to third-party library install directory")

if(THIRDPARTY_DIR)
    list(APPEND CMAKE_PREFIX_PATH ${THIRDPARTY_DIR})
    list(APPEND CMAKE_FIND_ROOT_PATH ${THIRDPARTY_DIR})
endif()

# Find libuv
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUV REQUIRED libuv)

# Find zlib
if(USE_ZLIB)
    find_package(ZLIB REQUIRED)
    message(STATUS "Found zlib: ${ZLIB_VERSION_STRING}")
endif()

# Find mbedTLS
if(USE_MBEDTLS)
    find_path(MBEDTLS_INCLUDE_DIR mbedtls/ssl.h
        HINTS ${THIRDPARTY_DIR}/include
    )
    find_library(MBEDTLS_LIBRARY mbedtls
        HINTS ${THIRDPARTY_DIR}/lib
    )
    find_library(MBEDCRYPTO_LIBRARY mbedcrypto
        HINTS ${THIRDPARTY_DIR}/lib
    )
    find_library(MBEDX509_LIBRARY mbedx509
        HINTS ${THIRDPARTY_DIR}/lib
    )
    
    if(MBEDTLS_INCLUDE_DIR AND MBEDTLS_LIBRARY AND MBEDCRYPTO_LIBRARY AND MBEDX509_LIBRARY)
        set(MBEDTLS_FOUND TRUE)
        message(STATUS "Found mbedTLS: ${MBEDTLS_INCLUDE_DIR}")
    else()
        message(FATAL_ERROR "mbedTLS not found")
    endif()
endif()

# Library sources
set(LIBRARY_SOURCES
    src/logger.cpp
    src/tcp_client.cpp
    src/data_reporter.cpp
)

# Create static library
add_library(iot-sdk STATIC ${LIBRARY_SOURCES})

# Include directories
target_include_directories(iot-sdk PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${LIBUV_INCLUDE_DIRS}
)

# Link libraries
target_link_libraries(iot-sdk PUBLIC
    ${LIBUV_LIBRARIES}
)

if(USE_ZLIB AND ZLIB_FOUND)
    target_include_directories(iot-sdk PUBLIC ${ZLIB_INCLUDE_DIRS})
    target_link_libraries(iot-sdk PUBLIC ZLIB::ZLIB)
    target_compile_definitions(iot-sdk PUBLIC USE_ZLIB=1)
endif()

if(USE_MBEDTLS AND MBEDTLS_FOUND)
    target_include_directories(iot-sdk PUBLIC ${MBEDTLS_INCLUDE_DIR})
    target_link_libraries(iot-sdk PUBLIC
        ${MBEDTLS_LIBRARY}
        ${MBEDCRYPTO_LIBRARY}
        ${MBEDX509_LIBRARY}
    )
    target_compile_definitions(iot-sdk PUBLIC USE_MBEDTLS=1)
endif()

# Compiler options
target_compile_options(iot-sdk PRIVATE
    -Wall -Wextra -Wpedantic
)

# Examples
if(BUILD_EXAMPLES)
    add_executable(iot-example examples/main.cpp)
    target_link_libraries(iot-example PRIVATE iot-sdk)

    add_executable(test-server examples/test_server.cpp)
    target_link_libraries(test-server PRIVATE ${LIBUV_LIBRARIES})
    target_include_directories(test-server PRIVATE ${LIBUV_INCLUDE_DIRS})
endif()

# Install
install(TARGETS iot-sdk
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)

install(DIRECTORY include/iot
    DESTINATION include
)

if(BUILD_EXAMPLES)
    install(TARGETS iot-example test-server
        RUNTIME DESTINATION bin
    )
endif()