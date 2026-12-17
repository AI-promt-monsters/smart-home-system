# CMakeList.txt: проект CMake для SmartHome; включите исходный код и определения,
# укажите здесь логику для конкретного проекта.
#

find_package(Crow CONFIG REQUIRED)

add_executable(SmartHome
    "include/device.h"
    "include/sensor.h"
    "include/controller.h"
    "src/controller.cpp"
    "src/main.cpp"
)

target_include_directories(SmartHome PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(SmartHome PRIVATE Crow::Crow)
set_target_properties(SmartHome PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)

# TODO: Добавьте тесты и целевые объекты, если это необходимо.
