# CMakeList.txt : CMake project for smart-home, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.10)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("smart-home")

set(BRAZIER
    brazier::orm
    brazier::core
    brazier::logger
)

find_package(brazier-core   CONFIG REQUIRED)
find_package(brazier-orm    CONFIG REQUIRED)
find_package(brazier-logger CONFIG REQUIRED)

# Add source to this project's executable.
add_executable (smart-home "smart-home.cpp" "smart-home.h"
    "include/devices/device.h"
    "include/devices/device_manager.h"
    "include/devices/light.h"
    "include/devices/heater.h"
    "include/devices/air_conditioner.h"
    "include/devices/alarm.h"
    "include/sensors/sensor.h"
    "include/sensors/sensor_manager.h"
    "include/automation/scenario.h"
    "include/automation/scenario_engine.h"
    "include/automation/energy_meter.h"
    "include/controllers/smart_home_controller.h"
    "include/sensors/humidity_sensor.h" 
    "include/sensors/light_sensor.h" 
    "include/sensors/motion_sensor.h"
    "include/sensors/temperature_sensor.h")

if(MSVC)
    target_compile_options(smart-home PRIVATE /EHsc)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${BRAZIER}
)

target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_custom_target(smart-home-frontend ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/frontend"
        "${CMAKE_CURRENT_BINARY_DIR}/frontend"
    COMMENT "Copying SmartHome frontend into the build directory"
)
add_dependencies(smart-home smart-home-frontend)

set_target_properties(smart-home PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(smart-home-issue3-tests "tests/issue3_tests.cpp")
    target_include_directories(smart-home-issue3-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(smart-home-issue3-tests PRIVATE ${BRAZIER} GTest::gtest_main)
    set_target_properties(smart-home-issue3-tests PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
    )
    if(MSVC)
        target_compile_options(smart-home-issue3-tests PRIVATE /EHsc)
    endif()
    add_test(NAME smart-home-issue3-tests COMMAND smart-home-issue3-tests)
endif()

# TODO: Add install targets if needed.