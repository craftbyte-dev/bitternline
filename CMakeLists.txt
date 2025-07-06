cmake_minimum_required(VERSION 3.25)

project(bitternline
  VERSION 0.5.0
  DESCRIPTION "Planning and running a solar saltworks"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BITTERNLINE_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(BITTERNLINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/Warnings.cmake)
include(cmake/Coverage.cmake)
include(cmake/Sanitizers.cmake)
include(GNUInstallDirs)

add_library(bitternline_core
  src/activity.cpp
  src/biology.cpp
  src/bittern.cpp
  src/brine.cpp
  src/byproducts.cpp
  src/capacity.cpp
  src/check.cpp
  src/climate.cpp
  src/conveyor.cpp
  src/cost.cpp
  src/csv.cpp
  src/date.cpp
  src/design.cpp
  src/earthworks.cpp
  src/evaporation.cpp
  src/freeboard.cpp
  src/grade.cpp
  src/expand.cpp
  src/harvest.cpp
  src/haul.cpp
  src/heat.cpp
  src/ini.cpp
  src/iodize.cpp
  src/json.cpp
  src/levels.cpp
  src/lifts.cpp
  src/minerals.cpp
  src/mixing.cpp
  src/path.cpp
  src/season.cpp
  src/pump.cpp
  src/purity.cpp
  src/readings.cpp
  src/report.cpp
  src/risk.cpp
  src/seawater.cpp
  src/seepage.cpp
  src/sensitivity.cpp
  src/settling.cpp
  src/ship.cpp
  src/simulate.cpp
  src/sluice.cpp
  src/tide.cpp
  src/survey.cpp
  src/svg.cpp
  src/text.cpp
  src/topics.cpp
  src/units.cpp
  src/wash.cpp
  src/winter.cpp
  src/works.cpp)
add_library(bitternline::core ALIAS bitternline_core)
configure_file(cmake/templates/version.hpp.in
  ${PROJECT_BINARY_DIR}/generated/bitternline/version.hpp @ONLY)
target_include_directories(bitternline_core PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(bitternline_core PUBLIC cxx_std_20)
bitternline_warnings(bitternline_core)
bitternline_coverage(bitternline_core)
bitternline_sanitize(bitternline_core)

add_library(bitternline_cli
  src/cli/args.cpp
  src/cli/brine_commands.cpp
  src/cli/building_commands.cpp
  src/cli/budget_commands.cpp
  src/cli/cli.cpp
  src/cli/climate_commands.cpp
  src/cli/common.cpp
  src/cli/design_commands.cpp
  src/cli/evaporation_commands.cpp
  src/cli/explain_commands.cpp
  src/cli/harvest_commands.cpp
  src/cli/hydraulics_commands.cpp
  src/cli/market_commands.cpp
  src/cli/mixing_commands.cpp
  src/cli/money_commands.cpp
  src/cli/readings_commands.cpp
  src/cli/review_commands.cpp
  src/cli/salt_commands.cpp
  src/cli/simulate_commands.cpp
  src/cli/table.cpp
  src/cli/weather_commands.cpp
  src/cli/works_commands.cpp)
add_library(bitternline::cli ALIAS bitternline_cli)
target_link_libraries(bitternline_cli PUBLIC bitternline::core)
bitternline_warnings(bitternline_cli)
bitternline_coverage(bitternline_cli)
bitternline_sanitize(bitternline_cli)

add_executable(bitternline src/cli/main.cpp)
target_link_libraries(bitternline PRIVATE bitternline::cli)
bitternline_warnings(bitternline)
bitternline_coverage(bitternline)
bitternline_sanitize(bitternline)

install(TARGETS bitternline RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS bitternline_core EXPORT bitternlineTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/bitternline DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${PROJECT_BINARY_DIR}/generated/bitternline/version.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bitternline)
install(EXPORT bitternlineTargets NAMESPACE bitternline::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bitternline)
install(FILES cmake/bitternlineConfig.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bitternline)

if(BITTERNLINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
