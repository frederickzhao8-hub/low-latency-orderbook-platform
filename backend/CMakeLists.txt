cmake_minimum_required(VERSION 3.24)

project(low_latency_orderbook_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

option(ENABLE_REDIS "Enable Redis stream adapter hooks" OFF)

find_package(Threads REQUIRED)

find_path(BOOST_INCLUDE_DIR
  NAMES boost/beast.hpp boost/asio.hpp
  HINTS
    /opt/homebrew/opt/boost/include
    /usr/local/include
    /usr/include
  REQUIRED
)

find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
  FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
  )
  FetchContent_MakeAvailable(nlohmann_json)
endif()

find_package(spdlog QUIET)
if(NOT spdlog_FOUND)
  FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.14.1
  )
  FetchContent_MakeAvailable(spdlog)
endif()

find_package(GTest QUIET)
if(NOT GTest_FOUND)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
  )
  FetchContent_MakeAvailable(googletest)
endif()

enable_testing()

add_library(orderbook_core
  src/engine/matching_engine.cpp
  src/engine/engine_service.cpp
  src/gateway/server.cpp
  src/gateway/websocket_hub.cpp
  src/metrics/latency_recorder.cpp
  src/metrics/metrics_collector.cpp
  src/metrics/throughput_counters.cpp
  src/persistence/event_store.cpp
  src/persistence/redis_stream_adapter.cpp
  src/transport/json.cpp
)

target_include_directories(orderbook_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${BOOST_INCLUDE_DIR}
)

target_compile_definitions(orderbook_core
  PUBLIC
    BOOST_ASIO_NO_DEPRECATED
    BOOST_ERROR_CODE_HEADER_ONLY
)

if(ENABLE_REDIS)
  target_compile_definitions(orderbook_core PUBLIC ENABLE_REDIS)
endif()

target_link_libraries(orderbook_core
  PUBLIC
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    Threads::Threads
)

add_executable(orderbook_server src/main.cpp)
target_link_libraries(orderbook_server PRIVATE orderbook_core)

add_executable(orderbook_benchmark benchmark/benchmark_main.cpp)
target_link_libraries(orderbook_benchmark PRIVATE orderbook_core)

add_executable(orderbook_tests
  tests/matching_engine_test.cpp
  tests/metrics_test.cpp
)

target_link_libraries(orderbook_tests
  PRIVATE
    orderbook_core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(orderbook_tests)
