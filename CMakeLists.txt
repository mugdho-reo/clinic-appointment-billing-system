cmake_minimum_required(VERSION 3.20)
project(ClinicAppointmentBillingSystem VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Enable GCC/Clang code coverage flags" OFF)
option(BUILD_SERVER "Build the REST API server executable" OFF)

include(FetchContent)

# --- Dependencies ---
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

FetchContent_Declare(
  nlohmann_json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(
  cpp_httplib
  URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.18.3.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(HTTPLIB_COMPILE OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cpp_httplib)

FetchContent_Declare(
  sqlite3_src
  URL https://www.sqlite.org/2025/sqlite-amalgamation-3490100.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3_src)

add_library(sqlite3 STATIC ${sqlite3_src_SOURCE_DIR}/sqlite3.c)
target_include_directories(sqlite3 PUBLIC ${sqlite3_src_SOURCE_DIR})
if(UNIX AND NOT APPLE)
  target_link_libraries(sqlite3 PRIVATE dl pthread)
endif()

# --- Core Library ---
file(GLOB_RECURSE CLINIC_CORE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/auth/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/patients/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/doctors/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/notifications/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/appointments/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/billing/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/reports/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/facade/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/api/*.cpp"
)

add_library(clinic_core STATIC ${CLINIC_CORE_SOURCES})
target_include_directories(clinic_core PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(clinic_core PUBLIC
  sqlite3
  nlohmann_json::nlohmann_json
  httplib::httplib
)

if(WIN32)
  target_compile_definitions(clinic_core PUBLIC _WIN32_WINNT=0x0A00 NOMINMAX)
  target_link_libraries(clinic_core PUBLIC ws2_32 crypt32)
else()
  target_link_libraries(clinic_core PUBLIC pthread)
endif()

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(clinic_core PRIVATE --coverage -O0 -g)
  target_link_options(clinic_core PUBLIC --coverage)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(clinic_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# --- Tests ---
enable_testing()

file(GLOB_RECURSE UNIT_TEST_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/*.cpp"
)
if(UNIT_TEST_SOURCES)
  add_executable(clinic_unit_tests ${UNIT_TEST_SOURCES})
  target_link_libraries(clinic_unit_tests PRIVATE
    clinic_core
    GTest::gtest_main
    GTest::gmock
  )
  if(MINGW)
    target_link_options(clinic_unit_tests PRIVATE -static-libgcc -static-libstdc++)
  endif()
  add_test(NAME clinic_unit_tests COMMAND clinic_unit_tests)
endif()

file(GLOB_RECURSE INTEGRATION_TEST_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/*.cpp"
)
if(INTEGRATION_TEST_SOURCES)
  add_executable(clinic_integration_tests ${INTEGRATION_TEST_SOURCES})
  target_link_libraries(clinic_integration_tests PRIVATE
    clinic_core
    GTest::gtest_main
    GTest::gmock
  )
  if(MINGW)
    target_link_options(clinic_integration_tests PRIVATE -static-libgcc -static-libstdc++)
  endif()
  add_test(NAME clinic_integration_tests COMMAND clinic_integration_tests)
endif()

if(BUILD_SERVER AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
  add_executable(clinic_server "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
  target_link_libraries(clinic_server PRIVATE clinic_core)
  if(MINGW)
    target_link_options(clinic_server PRIVATE -static-libgcc -static-libstdc++)
  endif()
endif()
