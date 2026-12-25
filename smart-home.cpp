#include "smart-home.h"
#include "controllers/smart_home_controller.h"
#include "devices/device_manager.h"
#include "sensors/sensor_manager.h"
#include <brazier/Core>
#include <brazier/orm.hpp>

#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>

namespace {

void registerFrontendRoutes(const std::filesystem::path& executableDirectory) {
    using Request = boost::beast::http::request<boost::beast::http::string_body>;
    using Response = boost::beast::http::response<boost::beast::http::string_body>;
    namespace http = boost::beast::http;

    const std::array resources{
        std::pair{ "/", std::pair{ "index.html", "text/html; charset=utf-8" } },
        std::pair{ "/style.css", std::pair{ "style.css", "text/css; charset=utf-8" } },
        std::pair{ "/script.js", std::pair{ "script.js", "text/javascript; charset=utf-8" } }
    };

    for (const auto& [route, resource] : resources) {
        brazier::Router::add(http::verb::get, route,
            [executableDirectory, filename = std::string(resource.first),
                contentType = std::string(resource.second)](
                const Request&, Response& response,
                const std::unordered_map<std::string, std::string>&) -> boost::asio::awaitable<void> {
                    const std::array candidates{
                        executableDirectory / "frontend" / filename,
                        executableDirectory.parent_path() / "frontend" / filename,
                        std::filesystem::current_path() / "frontend" / filename
                    };
                    std::ifstream file;
                    for (const auto& path : candidates) {
                        file.open(path, std::ios::binary);
                        if (file) {
                            break;
                        }
                        file.clear();
                    }

                    if (!file) {
                        response.result(http::status::not_found);
                        response.set(http::field::content_type, "text/plain; charset=utf-8");
                        response.body() = "Frontend resource not found";
                        response.prepare_payload();
                        co_return;
                    }

                    response.result(http::status::ok);
                    response.set(http::field::content_type, contentType);
                    response.body().assign(std::istreambuf_iterator<char>(file),
                        std::istreambuf_iterator<char>());
                    response.prepare_payload();
                    co_return;
                });
    }
}

}

using namespace brazier;

int main(int argc, char* argv[])
{
	brazier::ConfigManager::initGlobal("config.json");
	brazier::ConfigManager::getGlobal().setAutoSave(false);

	std::error_code pathError;
	const auto executablePath = argc > 0
		? std::filesystem::absolute(argv[0], pathError)
		: std::filesystem::current_path();
	const auto executableDirectory = pathError
		? std::filesystem::current_path()
		: executablePath.parent_path();
	registerFrontendRoutes(executableDirectory);

	smart_home::DeviceManager deviceManager;
	smart_home::SensorManager sensorManager;
	smart_home::SmartHomeController controller(deviceManager, sensorManager);
	controller.registerRoutes();

	std::string host = brazier::ConfigManager::getGlobal().get("server.host", "0.0.0.0");
	int port = brazier::ConfigManager::getGlobal().get("server.port", 3501);

	Server server(host, port);
	if (!server.initialize()) return 1;
	server.run();
}