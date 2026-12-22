#include "smart-home.h"
#include "controllers/smart_home_controller.h"
#include "devices/device_manager.h"
#include "sensors/sensor_manager.h"
#include <brazier/Core>
#include <brazier/orm.hpp>


using namespace brazier;

int main()
{
	brazier::ConfigManager::initGlobal("config.json");
	brazier::ConfigManager::getGlobal().setAutoSave(false);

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