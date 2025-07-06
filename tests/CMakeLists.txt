include(FetchContent)

FetchContent_Declare(Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.8.0.tar.gz
  URL_HASH SHA256=1ab2de20460d4641553addfdfe6acd4109d871d5531f8f519a52ea4926303087
  SYSTEM)
FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(bitternline_tests
  activity_test.cpp
  biology_test.cpp
  bittern_test.cpp
  brine_commands_test.cpp
  brine_test.cpp
  byproducts_test.cpp
  capacity_test.cpp
  check_test.cpp
  cli_fuzz_test.cpp
  cli_test.cpp
  climate_commands_test.cpp
  climate_test.cpp
  cost_test.cpp
  csv_test.cpp
  date_test.cpp
  design_commands_test.cpp
  design_test.cpp
  earthworks_test.cpp
  evaporation_test.cpp
  examples_test.cpp
  freeboard_test.cpp
  grade_test.cpp
  conveyor_test.cpp
  expand_test.cpp
  haul_test.cpp
  fuzz_test.cpp
  harvest_test.cpp
  heat_test.cpp
  ini_test.cpp
  iodize_test.cpp
  json_test.cpp
  json_shape_test.cpp
  minerals_test.cpp
  levels_test.cpp
  lifts_test.cpp
  mixing_test.cpp
  path_test.cpp
  moving_properties_test.cpp
  properties_test.cpp
  pump_test.cpp
  purity_test.cpp
  readme_test.cpp
  readings_commands_test.cpp
  readings_test.cpp
  report_test.cpp
  risk_test.cpp
  salt_commands_test.cpp
  season_test.cpp
  seawater_test.cpp
  seepage_test.cpp
  sensitivity_test.cpp
  settling_test.cpp
  simulate_commands_test.cpp
  simulate_properties_test.cpp
  simulate_test.cpp
  ship_test.cpp
  sluice_test.cpp
  tide_test.cpp
  winter_test.cpp
  survey_test.cpp
  svg_test.cpp
  text_test.cpp
  topics_test.cpp
  units_test.cpp
  wash_test.cpp
  works_commands_test.cpp
  works_test.cpp)
target_link_libraries(bitternline_tests PRIVATE bitternline::cli Catch2::Catch2WithMain)
target_include_directories(bitternline_tests PRIVATE ${PROJECT_SOURCE_DIR}/src/cli)
target_compile_definitions(bitternline_tests PRIVATE
  BITTERNLINE_EXAMPLES="${PROJECT_SOURCE_DIR}/examples")
bitternline_warnings(bitternline_tests)
bitternline_coverage(bitternline_tests)
bitternline_sanitize(bitternline_tests)
catch_discover_tests(bitternline_tests)
