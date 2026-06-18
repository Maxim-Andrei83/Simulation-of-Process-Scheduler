cmake_minimum_required(VERSION 3.15)
project(SchedulerSim)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -fno-exceptions")
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# all sources except main.cpp -> reusable by both app and tests
file(GLOB LIB_SOURCES "src/*.cpp")
list(REMOVE_ITEM LIB_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

# ---- application ----
add_executable(scheduler ${LIB_SOURCES} src/main.cpp)
target_include_directories(scheduler PRIVATE inc)

# ---- GoogleTest via FetchContent (URL download - no git required) ----
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)
enable_testing()

# gcovr must be found BEFORE the helper uses it
find_program(GCOVR gcovr)

get_filename_component(_compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
find_program(GCOV gcov HINTS "${_compiler_dir}" REQUIRED NO_DEFAULT_PATH)

# collects every per-binary coverage target so coverage_all can depend on them
set_property(GLOBAL PROPERTY COVERAGE_TARGETS "")

# shared helper: builds a test binary AND gives it its own
# independent clean+run+coverage target named  coverage_<name>.
# The clean step wipes ALL .gcno/.gcda under the build dir.
function(add_unit_test name)
  cmake_parse_arguments(T "" "" "SOURCES" ${ARGN})

  add_executable(${name} ${T_SOURCES})
  target_include_directories(${name} PRIVATE inc)
  target_link_libraries(${name} gtest gtest_main gmock)
  target_compile_definitions(${name} PRIVATE UNIT_TESTING)
  target_compile_options(${name} PRIVATE --coverage)
  target_link_options(${name} PRIVATE --coverage)
  gtest_discover_tests(${name}
    DISCOVERY_MODE PRE_TEST
  )

    if(GCOVR)
    set(_objdir "${CMAKE_BINARY_DIR}/CMakeFiles/${name}.dir")
    add_custom_target(coverage_${name}
      COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${name}
      COMMAND ${CMAKE_COMMAND} -DBUILD_DIR=${CMAKE_BINARY_DIR} -P ${CMAKE_SOURCE_DIR}/clean_coverage.cmake
      COMMAND ${CMAKE_BINARY_DIR}/${name}.exe
      COMMAND ${GCOVR}
              --gcov-executable  "${GCOV}"
              --root             "${CMAKE_SOURCE_DIR}"
              --object-directory "${_objdir}"
              --merge-mode-functions=separate
              --exclude          "(^|.*/)tests/.*"
              --exclude          "(^|.*/)_deps/.*"
              --exclude          ".*\\.hpp\$\$"
              --txt-metric       branch
              --txt              "${CMAKE_BINARY_DIR}/coverage_${name}.txt"
              --html-details     "${CMAKE_BINARY_DIR}/coverage_${name}.html"
      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_property(GLOBAL APPEND PROPERTY COVERAGE_TARGETS coverage_${name})
    set_property(GLOBAL APPEND PROPERTY COVERAGE_BINARIES ${name})
  endif()
endfunction()

# ---- test binaries (each automatically gets coverage_<name>) ----
add_unit_test(test_unit_policies SOURCES
  tests/TestPolicies.cpp
  src/LRUPolicy.cpp
  src/SievePolicy.cpp
)

add_unit_test(test_unit_statistics SOURCES
  tests/TestStatistics.cpp
  src/Statistics.cpp
)

add_unit_test(test_unit_algorithms SOURCES
  tests/TestAlgorithms.cpp
  src/RoundRobinAlgorithm.cpp
  src/PreemptivePriorityAlgorithm.cpp
  src/PreemptivePriorityAgingAlgorithm.cpp
  src/SRTFAlgorithm.cpp
  src/FCFSAlgorithm.cpp
)

add_unit_test(test_unit_memory SOURCES
  tests/TestMemoryManager.cpp
  src/MemoryManager.cpp
)

add_unit_test(test_unit_diskcontroller SOURCES
  tests/TestDiskController.cpp
  src/DiskController.cpp
)

add_unit_test(test_unit_scheduler SOURCES
  tests/TestScheduler.cpp
  src/Scheduler.cpp
  tests/Mocks/MemoryManagerStub.cpp
  tests/Mocks/StatisticsStub.cpp
  tests/Mocks/LoggerStub.cpp
  tests/Mocks/SystemProcessStub.cpp
  tests/Mocks/StateManagerStub.cpp
)

add_unit_test(test_unit_simulation SOURCES
  tests/TestSimulation.cpp
  src/Simulation.cpp
  tests/Mocks/SchedulerStub.cpp
  tests/Mocks/MemoryManagerStub.cpp
  tests/Mocks/DiskControllerStub.cpp
  tests/Mocks/StatisticsStub.cpp
  tests/Mocks/LoggerStub.cpp
  tests/Mocks/SystemProcessStub.cpp
  tests/Mocks/StateManagerStub.cpp
)
# Disable debug info for TestSimulation.cpp to avoid object file size limit on Windows
target_compile_options(test_unit_simulation PRIVATE -g0)

# ---- coverage_all : must come AFTER all add_unit_test calls so the property is populated ----
get_property(_cov_targets GLOBAL PROPERTY COVERAGE_TARGETS)
if(_cov_targets)
  add_custom_target(coverage_all DEPENDS ${_cov_targets}
    COMMENT "Generating separate coverage reports for all test binaries")
endif()


# ---- coverage_combined : ONE merged report across all binaries ----
get_property(_cov_bins GLOBAL PROPERTY COVERAGE_BINARIES)
if(GCOVR AND _cov_bins)
  # build a command list: build each binary, then run each binary
  set(_combined_cmds "")
  add_custom_target(coverage_combined
    # clean once up front
    COMMAND ${CMAKE_COMMAND} -DBUILD_DIR=${CMAKE_BINARY_DIR} -P ${CMAKE_SOURCE_DIR}/clean_coverage.cmake
    COMMENT "Combined coverage across all test binaries"
  )
  # build + run each binary, appending to the target (no wipe between them)
  foreach(_bin ${_cov_bins})
    add_custom_command(TARGET coverage_combined POST_BUILD
      COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${_bin}
      COMMAND ${CMAKE_BINARY_DIR}/${_bin}.exe
    )
  endforeach()
  # final gcovr over the WHOLE build dir - merged report
  add_custom_command(TARGET coverage_combined POST_BUILD
    COMMAND ${GCOVR}
            --gcov-executable  "${GCOV}"
            --root             "${CMAKE_SOURCE_DIR}"
            --object-directory "${CMAKE_BINARY_DIR}"
            --merge-mode-functions=merge-use-line-min
            --exclude          "(^|.*/)tests/.*"
            --exclude          "(^|.*/)_deps/.*"
            --exclude          ".*\\.hpp\$\$"
            --txt-metric       branch
            --txt              "${CMAKE_BINARY_DIR}/coverage_combined.txt"
            --html-details     "${CMAKE_BINARY_DIR}/coverage_combined.html"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  )
endif()