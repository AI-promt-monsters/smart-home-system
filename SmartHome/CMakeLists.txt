# CMakeList.txt: проект CMake для SmartHome; включите исходный код и определения,
# укажите здесь логику для конкретного проекта.
#

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.2.0
)
FetchContent_MakeAvailable(crow)

# Добавьте источник в исполняемый файл этого проекта.
add_executable (SmartHome   "include/device.h" "include/sensor.h" "include/controller.h" "src/controller.cpp" "src/main.cpp")

target_include_directories(smarthome PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(smarthome PRIVATE Crow::Crow)

if (CMAKE_VERSION VERSION_GREATER 3.16)
  set_property(TARGET SmartHome PROPERTY CXX_STANDARD 20)
endif()

# TODO: Добавьте тесты и целевые объекты, если это необходимо.
