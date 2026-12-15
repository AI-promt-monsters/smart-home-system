# CMakeList.txt: проект CMake для SmartHome; включите исходный код и определения,
# укажите здесь логику для конкретного проекта.
#

# Добавьте источник в исполняемый файл этого проекта.
add_executable (SmartHome "SmartHome.cpp" "SmartHome.h" "include/devices.h" "include/sensors.h" "include/scenarios.h" "include/core.h" "src/core.cpp" "src/scenarios.cpp" "src/sensors.cpp" "src/devices.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET SmartHome PROPERTY CXX_STANDARD 20)
endif()

# TODO: Добавьте тесты и целевые объекты, если это необходимо.
