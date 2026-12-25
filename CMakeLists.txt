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
    "include/controllers/smart_home_controller.h"
    "include/sensors/humidity_sensor.h" 
    "include/sensors/light_sensor.h" 
    "include/sensors/motion_sensor.h"
    "include/sensors/temperature_sensor.h")

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${BRAZIER}
)

target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET smart-home PROPERTY CXX_STANDARD 20)
endif()

# TODO: Add tests and install targets if needed.