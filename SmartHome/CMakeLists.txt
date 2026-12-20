include(FetchContent)

FetchContent_Declare(asio
    URL https://github.com/chriskohlhoff/asio/archive/refs/tags/asio-1-38-2.tar.gz
)
FetchContent_GetProperties(asio)
if(NOT asio_POPULATED)
    FetchContent_Populate(asio)
endif()
set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include" CACHE PATH "Asio headers" FORCE)

FetchContent_Declare(crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.2.0
)
FetchContent_MakeAvailable(crow)

add_executable(smarthome
    "src/controller.cpp"
    "src/main.cpp"
)

target_include_directories(smarthome PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(smarthome PRIVATE ${ASIO_INCLUDE_DIR})
target_link_libraries(smarthome PRIVATE Crow::Crow)
set_property(TARGET smarthome PROPERTY CXX_STANDARD 20)
set_property(TARGET smarthome PROPERTY CXX_STANDARD_REQUIRED ON)

if(WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0601)
endif()
