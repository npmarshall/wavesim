cmake_minimum_required(VERSION 3.20)

project(
  wavesim
  VERSION 0.1.0
  LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

add_executable(wavesim)
target_include_directories(wavesim PRIVATE "include")
add_subdirectory("src")

find_package(OpenMP REQUIRED)
target_link_libraries(wavesim PRIVATE OpenMP::OpenMP_C)

file(
  DOWNLOAD
  https://github.com/cpm-cmake/CPM.cmake/releases/download/v0.40.8/CPM.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake
  EXPECTED_HASH
    SHA256=78ba32abdf798bc616bab7c73aac32a17bbd7b06ad9e26a6add69de8f3ae4791)

# Set the CPM source cache to the user's home directory
if(DEFINED ENV{HOME})
  set(CPM_SOURCE_CACHE
      "$ENV{HOME}/.cache/CPM"
      CACHE PATH "CPM source cache")
elseif(DEFINED ENV{USERPROFILE})
  set(CPM_SOURCE_CACHE
      "$ENV{USERPROFILE}/.cache/CPM"
      CACHE PATH "CPM source cache")
endif()

include(${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake)

cpmaddpackage("gh:pantoniou/libfyaml@1.0.0-alpha8")

target_link_libraries(wavesim PRIVATE libfyaml::libfyaml)

if(MSVC)
  target_compile_options(wavesim PRIVATE /std:c11 /experimental:c11atomics)
else()
  target_compile_options(wavesim PRIVATE -Wall -Wextra -O3 -g)
endif()

if(ENABLE_ASAN)
  if(MSVC)
    target_compile_options(wavesim PRIVATE /fsanitize=address)
  else()
    target_compile_options(wavesim PRIVATE -fsanitize=address
                                           -fno-omit-frame-pointer)
    target_link_options(wavesim PRIVATE -fsanitize=address)
  endif()
endif()

install(TARGETS wavesim RUNTIME DESTINATION bin)
install(FILES $<TARGET_RUNTIME_DLLS:wavesim> DESTINATION bin)
