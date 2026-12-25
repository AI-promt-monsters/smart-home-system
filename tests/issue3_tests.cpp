#include "automation/energy_meter.h"
#include "automation/scenario_engine.h"
#include "controllers/smart_home_controller.h"
#include "devices/light.h"
#include "sensors/sensor.h"

#include <gtest/gtest.h>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/use_future.hpp>
#include <boost/beast/http.hpp>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

class ControlledNumericSensor final : public smart_home::Sensor {
public:
	explicit ControlledNumericSensor(std::string id, double value = 0.0)
		: Sensor(std::move(id), "controlled numeric", "temperature"), value(value) {}

	nlohmann::json getReading() const override {
		++readCount;
		return {{"value", value.load()}};
	}

	std::atomic<double> value;
	mutable std::atomic_int readCount{0};
};

class ControlledMotionSensor final : public smart_home::Sensor {
public:
	explicit ControlledMotionSensor(std::string id)
		: Sensor(std::move(id), "controlled motion", "motion") {}

	nlohmann::json getReading() const override {
		++readCount;
		return {{"motion", motion.load()}};
	}

	std::atomic_bool motion{false};
	mutable std::atomic_int readCount{0};
};

class CountingDevice final : public smart_home::Device {
public:
	explicit CountingDevice(std::string id, std::string type = "light")
		: Device(std::move(id), "controlled device", std::move(type)) {}

	void turnOn() override {
		++turnOnCount;
		Device::turnOn();
	}

	void turnOff() override {
		++turnOffCount;
		Device::turnOff();
	}

	int turnOnCount = 0;
	int turnOffCount = 0;
};

class WaitableDevice final : public smart_home::Device {
public:
	WaitableDevice() : Device("waitable", "waitable device", "light") {}

	void turnOn() override {
		Device::turnOn();
		{
			std::lock_guard<std::mutex> lock(mutex_);
			turnedOn_ = true;
		}
		condition_.notify_one();
	}

	bool waitUntilOn(std::chrono::milliseconds timeout) {
		std::unique_lock<std::mutex> lock(mutex_);
		return condition_.wait_for(lock, timeout, [this] { return turnedOn_; });
	}

private:
	std::mutex mutex_;
	std::condition_variable condition_;
	bool turnedOn_ = false;
};

smart_home::Scenario parseScenario(const nlohmann::json& json) {
	std::string error;
	auto scenario = smart_home::Scenario::fromJson(json, error);
	if (!scenario) {
		throw std::runtime_error(error);
	}
	return std::move(*scenario);
}

nlohmann::json numericScenario(const std::string& sensorId, const std::string& targetId,
	double threshold, bool enabled = true) {
	return {
		{"name", "numeric test"},
		{"enabled", enabled},
		{"trigger", {{"sensor_id", sensorId}, {"operator", ">="}, {"value", threshold}}},
		{"action", {{"type", "turn_on"}, {"target_id", targetId}}}
	};
}

using Request = boost::beast::http::request<boost::beast::http::string_body>;
using Response = boost::beast::http::response<boost::beast::http::string_body>;

Response callRoute(boost::beast::http::verb method, const std::string& target,
	const std::string& body = {}) {
	boost::asio::io_context context;
	Request request{method, target, 11};
	request.body() = body;
	request.prepare_payload();

	Response response;
	auto result = boost::asio::co_spawn(context,
		brazier::Router::handle_request(request, response), boost::asio::use_future);
	context.run();
	result.get();
	return response;
}

TEST(ScenarioEngineTests, NumericTriggerRequiresThresholdCrossingAndCanFireAgain) {
	smart_home::ScenarioEngine engine;
	auto sensor = std::make_shared<ControlledNumericSensor>("sensor", 27.5);
	auto device = std::make_shared<CountingDevice>("device");
	ASSERT_TRUE(engine.addScenario(parseScenario(numericScenario("sensor", "device", 28.0))));

	engine.evaluate({sensor}, {device});
	EXPECT_FALSE(device->isEnabled());

	sensor->value = 28.3;
	engine.evaluate({sensor}, {device});
	EXPECT_TRUE(device->isEnabled());
	EXPECT_EQ(device->turnOnCount, 1);

	sensor->value = 28.5;
	engine.evaluate({sensor}, {device});
	EXPECT_EQ(device->turnOnCount, 1);

	engine.setDeviceState(device, false);
	engine.evaluate({sensor}, {device});
	EXPECT_FALSE(device->isEnabled());

	sensor->value = 27.0;
	engine.evaluate({sensor}, {device});
	sensor->value = 28.1;
	engine.evaluate({sensor}, {device});
	EXPECT_TRUE(device->isEnabled());
	EXPECT_EQ(device->turnOnCount, 2);
}

TEST(ScenarioEngineTests, LessThanOrEqualTriggerFiresWhenCrossingDownward) {
	smart_home::ScenarioEngine engine;
	auto sensor = std::make_shared<ControlledNumericSensor>("sensor", 23.0);
	auto device = std::make_shared<CountingDevice>("device");
	auto scenarioJson = numericScenario("sensor", "device", 22.0);
	scenarioJson["trigger"]["operator"] = "<=";
	ASSERT_TRUE(engine.addScenario(parseScenario(scenarioJson)));

	engine.evaluate({sensor}, {device});
	EXPECT_FALSE(device->isEnabled());
	sensor->value = 21.5;
	engine.evaluate({sensor}, {device});
	EXPECT_TRUE(device->isEnabled());
}

TEST(ScenarioEngineTests, FirstSatisfiedNumericAndMotionReadingsCanFire) {
	smart_home::ScenarioEngine engine;
	auto temperature = std::make_shared<ControlledNumericSensor>("temperature", 29.0);
	auto motion = std::make_shared<ControlledMotionSensor>("motion");
	auto numericDevice = std::make_shared<CountingDevice>("numeric-device");
	auto motionDevice = std::make_shared<CountingDevice>("motion-device");

	ASSERT_TRUE(engine.addScenario(parseScenario(numericScenario("temperature", "numeric-device", 28.0))));
	auto motionScenario = nlohmann::json{
		{"name", "motion test"}, {"enabled", true},
		{"trigger", {{"sensor_id", "motion"}, {"operator", "motion_detected"}}},
		{"action", {{"type", "turn_on"}, {"target_id", "motion-device"}}}
	};
	ASSERT_TRUE(engine.addScenario(parseScenario(motionScenario)));

	motion->motion = true;
	engine.evaluate({temperature, motion}, {numericDevice, motionDevice});
	EXPECT_TRUE(numericDevice->isEnabled());
	EXPECT_TRUE(motionDevice->isEnabled());

	engine.setDeviceState(motionDevice, false);
	engine.evaluate({temperature, motion}, {numericDevice, motionDevice});
	EXPECT_FALSE(motionDevice->isEnabled());
	motion->motion = false;
	engine.evaluate({temperature, motion}, {numericDevice, motionDevice});
	motion->motion = true;
	engine.evaluate({temperature, motion}, {numericDevice, motionDevice});
	EXPECT_TRUE(motionDevice->isEnabled());
	EXPECT_EQ(motionDevice->turnOnCount, 2);
}

TEST(ScenarioEngineTests, DisabledScenarioDoesNotFireAndReenableInitializesTrigger) {
	smart_home::ScenarioEngine engine;
	auto sensor = std::make_shared<ControlledNumericSensor>("sensor", 30.0);
	auto device = std::make_shared<CountingDevice>("device");
	const auto scenario = engine.addScenario(parseScenario(numericScenario("sensor", "device", 28.0, false)));
	ASSERT_TRUE(scenario);

	engine.evaluate({sensor}, {device});
	EXPECT_FALSE(device->isEnabled());
	ASSERT_TRUE(engine.setScenarioEnabled(scenario->getId(), true));
	engine.evaluate({sensor}, {device});
	EXPECT_TRUE(device->isEnabled());
}

TEST(ScenarioEngineTests, ReadsEachSensorOnceForMultipleScenariosAndSkipsInactiveSensors) {
	smart_home::ScenarioEngine engine;
	auto sensor = std::make_shared<ControlledNumericSensor>("sensor", 30.0);
	auto first = std::make_shared<CountingDevice>("first");
	auto second = std::make_shared<CountingDevice>("second");
	ASSERT_TRUE(engine.addScenario(parseScenario(numericScenario("sensor", "first", 25.0))));
	ASSERT_TRUE(engine.addScenario(parseScenario(numericScenario("sensor", "second", 28.0))));

	engine.evaluate({sensor}, {first, second});
	EXPECT_EQ(sensor->readCount, 1);
	EXPECT_TRUE(first->isEnabled());
	EXPECT_TRUE(second->isEnabled());

	sensor->setActive(false);
	engine.evaluate({sensor}, {first, second});
	EXPECT_EQ(sensor->readCount, 1);
}

TEST(ScenarioEngineTests, TypeTargetsApplyConditionsIndependentlyToEachDevice) {
	smart_home::ScenarioEngine engine;
	auto sensor = std::make_shared<ControlledNumericSensor>("sensor", 30.0);
	auto onDevice = std::make_shared<CountingDevice>("on-device");
	auto offDevice = std::make_shared<CountingDevice>("off-device");
	onDevice->turnOn();
	auto scenarioJson = numericScenario("sensor", "unused", 28.0);
	scenarioJson["action"].erase("target_id");
	scenarioJson["action"]["target_type"] = "light";
	scenarioJson["action"]["type"] = "turn_off";
	scenarioJson["condition"] = {{"device_state", "on"}};
	ASSERT_TRUE(engine.addScenario(parseScenario(scenarioJson)));

	engine.evaluate({sensor}, {onDevice, offDevice});
	EXPECT_FALSE(onDevice->isEnabled());
	EXPECT_FALSE(offDevice->isEnabled());
	EXPECT_EQ(onDevice->turnOffCount, 1);
	EXPECT_EQ(offDevice->turnOffCount, 0);
}

TEST(ScenarioEngineTests, MissingTargetsAreIgnoredWithoutCrashing) {
	smart_home::ScenarioEngine engine;
	auto sensor = std::make_shared<ControlledNumericSensor>("sensor", 30.0);
	ASSERT_TRUE(engine.addScenario(parseScenario(numericScenario("sensor", "missing", 28.0))));
	EXPECT_NO_THROW(engine.evaluate({sensor}, {}));
}

TEST(ScenarioEngineTests, PeriodicEvaluationRunsWithoutSensorHttpRequests) {
	smart_home::ScenarioEngine engine;
	smart_home::DeviceManager devices;
	smart_home::SensorManager sensors;
	auto sensor = std::make_shared<ControlledNumericSensor>("periodic-sensor", 30.0);
	auto device = std::make_shared<WaitableDevice>();
	ASSERT_TRUE(sensors.registerSensor(sensor));
	ASSERT_TRUE(devices.registerDevice(device));
	ASSERT_TRUE(engine.addScenario(parseScenario(
		numericScenario("periodic-sensor", "waitable", 28.0))));

	engine.start(devices, sensors);
	const bool fired = device->waitUntilOn(std::chrono::seconds(3));
	engine.stop();
	EXPECT_TRUE(fired);
	EXPECT_TRUE(device->isEnabled());
	EXPECT_EQ(sensor->readCount, 1);
}

TEST(ScenarioModelTests, RejectsInvalidOperatorsAndAmbiguousTargets) {
	std::string error;
	auto unknownOperator = numericScenario("sensor", "device", 28.0);
	unknownOperator["trigger"]["operator"] = "!=";
	EXPECT_FALSE(smart_home::Scenario::fromJson(unknownOperator, error));

	auto ambiguousTargets = numericScenario("sensor", "device", 28.0);
	ambiguousTargets["action"]["target_type"] = "light";
	EXPECT_FALSE(smart_home::Scenario::fromJson(ambiguousTargets, error));

	auto invalidCondition = numericScenario("sensor", "device", 28.0);
	invalidCondition["condition"] = {{"device_state", "unknown"}};
	EXPECT_FALSE(smart_home::Scenario::fromJson(invalidCondition, error));
}

TEST(EnergyMeterTests, IncludesAllDevicesAndSumsConditionalWatts) {
	auto light = std::make_shared<smart_home::Light>("1", "Lamp");
	auto heater = std::make_shared<smart_home::Heater>("2", "Heater");
	auto airConditioner = std::make_shared<smart_home::AirConditioner>("3", "AC");
	auto alarm = std::make_shared<smart_home::Alarm>("4", "Alarm");
	auto unknown = std::make_shared<CountingDevice>("5", "unknown");

	light->turnOn();
	airConditioner->turnOn();
	unknown->turnOn();
	const auto result = smart_home::EnergyMeter::summarize(
		{light, heater, airConditioner, alarm, unknown});

	EXPECT_EQ(result["total_watts"], 1210);
	EXPECT_EQ(result["per_device"]["1"], 10);
	EXPECT_EQ(result["per_device"]["2"], 0);
	EXPECT_EQ(result["per_device"]["3"], 1200);
	EXPECT_EQ(result["per_device"]["4"], 0);
	EXPECT_EQ(result["per_device"]["5"], 0);
}

TEST(ManagerConcurrencyTests, ConcurrentRegistrationAndSnapshotsRemainConsistent) {
	smart_home::DeviceManager manager;
	std::vector<std::thread> threads;
	for (int worker = 0; worker < 4; ++worker) {
		threads.emplace_back([worker, &manager] {
			for (int index = 0; index < 50; ++index) {
				const auto id = std::to_string(worker * 50 + index);
				EXPECT_TRUE(manager.registerDevice(std::make_shared<smart_home::Light>(id, "Lamp")));
				EXPECT_NE(manager.getDeviceById(id), nullptr);
				EXPECT_FALSE(manager.getAllDevices().empty());
			}
		});
	}
	for (auto& thread : threads) {
		thread.join();
	}
	EXPECT_EQ(manager.getAllDevices().size(), 200U);
}

TEST(ControllerApiTests, KeepsDeviceAndSensorRoutesAndHandlesScenarioAndEnergyRequests) {
	smart_home::DeviceManager devices;
	smart_home::SensorManager sensors;
	auto light = std::make_shared<smart_home::Light>("api-light", "API lamp");
	auto sensor = std::make_shared<ControlledNumericSensor>("api-sensor", 30.0);
	ASSERT_TRUE(devices.registerDevice(light));
	ASSERT_TRUE(sensors.registerSensor(sensor));

	smart_home::SmartHomeController controller(devices, sensors);
	controller.registerRoutes();

	auto devicesResponse = callRoute(boost::beast::http::verb::get, "/api/devices");
	EXPECT_EQ(devicesResponse.result(), boost::beast::http::status::ok);
	EXPECT_EQ(nlohmann::json::parse(devicesResponse.body()).size(), 1U);

	auto sensorsResponse = callRoute(boost::beast::http::verb::get, "/api/sensors");
	EXPECT_EQ(sensorsResponse.result(), boost::beast::http::status::ok);
	EXPECT_EQ(nlohmann::json::parse(sensorsResponse.body()).size(), 1U);

	auto energyResponse = callRoute(boost::beast::http::verb::get, "/api/energy/summary");
	auto energy = nlohmann::json::parse(energyResponse.body());
	EXPECT_EQ(energy["total_watts"], 0);
	EXPECT_EQ(energy["per_device"]["api-light"], 0);

	auto turnOnResponse = callRoute(boost::beast::http::verb::post, "/api/devices/api-light/on");
	EXPECT_EQ(turnOnResponse.result(), boost::beast::http::status::ok);
	EXPECT_TRUE(light->isEnabled());
	energyResponse = callRoute(boost::beast::http::verb::get, "/api/energy/summary");
	EXPECT_EQ(nlohmann::json::parse(energyResponse.body())["total_watts"], 10);

	const auto validScenario = nlohmann::json{
		{"name", "API scenario"}, {"enabled", false},
		{"trigger", {{"sensor_id", "api-sensor"}, {"operator", ">="}, {"value", 28.0}}},
		{"action", {{"type", "turn_on"}, {"target_type", "light"}}}
	};
	auto createResponse = callRoute(boost::beast::http::verb::post, "/api/scenarios", validScenario.dump());
	ASSERT_EQ(createResponse.result(), boost::beast::http::status::created);
	const auto created = nlohmann::json::parse(createResponse.body());
	ASSERT_TRUE(created.contains("id"));
	const auto scenarioId = created["id"].get<std::string>();

	auto scenariosResponse = callRoute(boost::beast::http::verb::get, "/api/scenarios");
	const auto listedScenarios = nlohmann::json::parse(scenariosResponse.body());
	ASSERT_EQ(listedScenarios.size(), 1U);
	EXPECT_EQ(listedScenarios[0]["id"], scenarioId);

	auto enableResponse = callRoute(boost::beast::http::verb::post,
		"/api/scenarios/" + scenarioId + "/enable");
	EXPECT_EQ(enableResponse.result(), boost::beast::http::status::ok);
	EXPECT_TRUE(nlohmann::json::parse(enableResponse.body())["enabled"]);

	auto disableResponse = callRoute(boost::beast::http::verb::post,
		"/api/scenarios/" + scenarioId + "/disable");
	EXPECT_EQ(disableResponse.result(), boost::beast::http::status::ok);
	EXPECT_FALSE(nlohmann::json::parse(disableResponse.body())["enabled"]);

	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/scenarios", "{").result(),
		boost::beast::http::status::bad_request);
	auto invalidOperator = validScenario;
	invalidOperator["trigger"]["operator"] = "invalid";
	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/scenarios", invalidOperator.dump()).result(),
		boost::beast::http::status::bad_request);
	auto invalidAction = validScenario;
	invalidAction["action"]["type"] = "toggle";
	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/scenarios", invalidAction.dump()).result(),
		boost::beast::http::status::bad_request);
	auto missingSensor = validScenario;
	missingSensor["trigger"]["sensor_id"] = "missing";
	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/scenarios", missingSensor.dump()).result(),
		boost::beast::http::status::bad_request);
	auto missingDevice = validScenario;
	missingDevice["action"].erase("target_type");
	missingDevice["action"]["target_id"] = "missing";
	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/scenarios", missingDevice.dump()).result(),
		boost::beast::http::status::bad_request);
	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/scenarios/unknown/enable").result(),
		boost::beast::http::status::not_found);
	EXPECT_EQ(callRoute(boost::beast::http::verb::post, "/api/devices/missing/on").result(),
		boost::beast::http::status::not_found);

	constexpr int requestCount = 12;
	std::vector<unsigned int> responseCodes(requestCount);
	std::vector<std::thread> requests;
	for (int index = 0; index < requestCount; ++index) {
		requests.emplace_back([index, &responseCodes] {
			const auto response = callRoute(boost::beast::http::verb::post, "/api/devices",
				R"({"type":"light","name":"Concurrent lamp"})");
			responseCodes[index] = response.result_int();
		});
	}
	for (auto& request : requests) {
		request.join();
	}
	for (const auto status : responseCodes) {
		EXPECT_EQ(status, static_cast<unsigned int>(boost::beast::http::status::created));
	}
	EXPECT_EQ(devices.getAllDevices().size(), static_cast<std::size_t>(requestCount + 1));
}

}
