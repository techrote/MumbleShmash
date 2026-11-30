cmake_minimum_required(VERSION 3.20)
project(MSHPhysical LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(PHYSICAL_PORTABLE "Disable ISA translation units" OFF)
option(PHYSICAL_SANITIZE "ASan and UBSan for the new harness and portable implementations" OFF)
set(XX_DIR "" CACHE PATH "Optional exact pinned xxHash checkout")
find_package(Threads REQUIRED)
add_library(physical_wide STATIC ../wide-silicon/wide.cpp)
add_library(physical_evo STATIC ../evolution-128/batch.cpp)
add_library(physical_original STATIC ../../upstream/murmur3/MurmurHash3.cpp)
target_include_directories(physical_original PUBLIC ../../upstream/murmur3)
if(NOT MSVC)
  target_compile_options(physical_original PRIVATE -fno-strict-aliasing)
endif()
if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|x64)$" AND NOT PHYSICAL_PORTABLE)
  target_sources(physical_wide PRIVATE ../wide-silicon/avx2.cpp)
  target_sources(physical_evo PRIVATE ../evolution-128/avx2.cpp)
  target_compile_definitions(physical_wide PUBLIC WIDE_X86=1)
  target_compile_definitions(physical_evo PUBLIC EVO_X86=1)
  if(MSVC)
    set_source_files_properties(../wide-silicon/avx2.cpp ../evolution-128/avx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
  else()
    set_source_files_properties(../wide-silicon/avx2.cpp ../evolution-128/avx2.cpp PROPERTIES COMPILE_OPTIONS "-march=x86-64;-mavx2")
    set_source_files_properties(../wide-silicon/wide.cpp ../evolution-128/batch.cpp PROPERTIES COMPILE_OPTIONS "-march=x86-64;-mno-avx")
  endif()
endif()
add_executable(msh_physical physical.cpp)
target_link_libraries(msh_physical PRIVATE physical_wide physical_evo physical_original Threads::Threads)
target_compile_definitions(msh_physical PRIVATE NOMINMAX)
if(XX_DIR)
  find_package(Git REQUIRED)
  execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${XX_DIR}" rev-parse HEAD OUTPUT_VARIABLE xxrev OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${XX_DIR}" status --porcelain --untracked-files=all OUTPUT_VARIABLE xxdirty OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
  if(NOT xxrev STREQUAL "e626a72bc2321cd320e953a0ccf1584cad60f363" OR NOT xxdirty STREQUAL "")
    message(FATAL_ERROR "Wrong xxHash dependency")
  endif()
  target_include_directories(msh_physical PRIVATE "${XX_DIR}")
  target_compile_definitions(msh_physical PRIVATE PHYSICAL_XX=1)
endif()
if(PHYSICAL_SANITIZE)
  if(MSVC OR NOT PHYSICAL_PORTABLE)
    message(FATAL_ERROR "Use portable Clang/GCC sanitizer build")
  endif()
  foreach(t physical_wide physical_evo msh_physical)
    target_compile_options(${t} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  endforeach()
  target_link_options(msh_physical PRIVATE -fsanitize=address,undefined)
endif()
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/physical-build-$<CONFIG>.txt" CONTENT
"compiler=${CMAKE_CXX_COMPILER}
compiler_id=${CMAKE_CXX_COMPILER_ID}
compiler_version=${CMAKE_CXX_COMPILER_VERSION}
generator=${CMAKE_GENERATOR}
processor=${CMAKE_SYSTEM_PROCESSOR}
config=$<CONFIG>
flags=${CMAKE_CXX_FLAGS}
release_flags=${CMAKE_CXX_FLAGS_RELEASE}
portable=${PHYSICAL_PORTABLE}
sanitize=${PHYSICAL_SANITIZE}
xx=${XX_DIR}
msvc_runtime=${CMAKE_MSVC_RUNTIME_LIBRARY}
")
enable_testing()
add_test(NAME physical_correctness COMMAND msh_physical --test)
