#pragma once

#include "devices/device_manager.h"
#include "sensors/sensor_manager.h"

#include "devices/light.h"
#include "devices/heater.h"
#include "devices/air_conditioner.h"
#include "devices/alarm.h"
#include "sensors/temperature_sensor.h"
#include "sensors/humidity_sensor.h"
#include "sensors/motion_sensor.h"
#include "sensors/light_sensor.h"

#include <atomic>

#include <brazier/Router/Router.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/beast/http.hpp>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <unordered_map>

namespace smart_home {

class SmartHomeController {
public:
    using Request = boost::beast::http::request<boost::beast::http::string_body>;
    using Response = boost::beast::http::response<boost::beast::http::string_body>;
    using RouteParams = std::unordered_map<std::string, std::string>;

    SmartHomeController(DeviceManager& devices, SensorManager& sensors)
        : devices_(devices), sensors_(sensors) {}

    void registerRoutes() {
        if (routesRegistered_) {
            return;
        }

        brazier::Router::add(boost::beast::http::verb::get, "/api/devices",
            [this](const Request&, Response& response, const RouteParams&) -> boost::asio::awaitable<void> {
                auto result = nlohmann::json::array();
                for (const auto& device : devices_.getAllDevices()) {
                    result.push_back(device->toJson());
                }
                writeJson(response, boost::beast::http::status::ok, result);
                co_return;
            });

        brazier::Router::add(boost::beast::http::verb::get, "/api/sensors",
            [this](const Request&, Response& response, const RouteParams&) -> boost::asio::awaitable<void> {
                auto result = nlohmann::json::array();
                for (const auto& sensor : sensors_.getAllSensors()) {
                    result.push_back(sensor->toJson());
                }
                writeJson(response, boost::beast::http::status::ok, result);
                co_return;
            });

        brazier::Router::add(boost::beast::http::verb::post, "/api/devices",
            [this](const Request& request, Response& response, const RouteParams&)
                -> boost::asio::awaitable<void> {
                nlohmann::json body;
                try {
                    body = nlohmann::json::parse(request.body());
                }
                catch (const std::exception&) {
                    writeJson(response, boost::beast::http::status::bad_request,
                        {{"error", "Invalid JSON"}});
                    co_return;
                }

                const std::string type = body.value("type", "");
                const std::string name = body.value("name", "");
                if (type.empty() || name.empty()) {
                    writeJson(response, boost::beast::http::status::bad_request,
                        {{"error", "Fields 'type' and 'name' are required"}});
                    co_return;
                }

                static std::atomic_uint64_t counter{1};
                const std::string id = std::to_string(counter.fetch_add(1));

                std::shared_ptr<Device> device;
                if (type == "light") {
                    device = std::make_shared<Light>(id, name);
                }
                else if (type == "heater") {
                    device = std::make_shared<Heater>(id, name);
                }
                else if (type == "air_conditioner") {
                    device = std::make_shared<AirConditioner>(id, name);
                }
                else if (type == "alarm") {
                    device = std::make_shared<Alarm>(id, name);
                }
                else {
                    writeJson(response, boost::beast::http::status::bad_request,
                        {{"error", "Unknown device type: " + type}});
                    co_return;
                }

                if (!devices_.registerDevice(device)) {
                    writeJson(response, boost::beast::http::status::internal_server_error,
                        {{"error", "Failed to register device"}});
                    co_return;
                }

                writeJson(response, boost::beast::http::status::created, device->toJson());
                co_return;
            });

        brazier::Router::add(boost::beast::http::verb::post, "/api/sensors",
            [this](const Request& request, Response& response, const RouteParams&)
            -> boost::asio::awaitable<void> {
                nlohmann::json body;
                try {
                    body = nlohmann::json::parse(request.body());
                }
                catch (const std::exception&) {
                    writeJson(response, boost::beast::http::status::bad_request,
                        { {"error", "Invalid JSON"} });
                    co_return;
                }
                const std::string type = body.value("type", "");
                const std::string name = body.value("name", "");
                if (type.empty() || name.empty()) {
                    writeJson(response, boost::beast::http::status::bad_request,
                        { {"error", "Fields 'type' and 'name' are required"} });
                    co_return;
                }
                static std::atomic_uint64_t sensorCounter{ 1 };
                const std::string id = std::to_string(sensorCounter.fetch_add(1));
                std::shared_ptr<Sensor> sensor;
                if (type == "temperature") {
                    sensor = std::make_shared<TemperatureSensor>(id, name);
                }
                else if (type == "humidity") {
                    sensor = std::make_shared<HumiditySensor>(id, name);
                }
                else if (type == "motion") {
                    sensor = std::make_shared<MotionSensor>(id, name);
                }
                else if (type == "light") {
                    sensor = std::make_shared<LightSensor>(id, name);
                }
                else {
                    writeJson(response, boost::beast::http::status::bad_request,
                        { {"error", "Unknown sensor type: " + type} });
                    co_return;
                }
                if (!sensors_.registerSensor(sensor)) {
                    writeJson(response, boost::beast::http::status::internal_server_error,
                        { {"error", "Failed to register sensor"} });
                    co_return;
                }
                writeJson(response, boost::beast::http::status::created, sensor->toJson());
                co_return;
            });

        registerDeviceAction("/api/devices/:id/on", true);
        registerDeviceAction("/api/devices/:id/off", false);
        routesRegistered_ = true;
    }

private:
    static void writeJson(Response& response, boost::beast::http::status status,
        const nlohmann::json& body) {
        response.result(status);
        response.set(boost::beast::http::field::content_type, "application/json");
        response.body() = body.dump();
        response.prepare_payload();
    }

    void registerDeviceAction(const std::string& path, bool enabled) {
        brazier::Router::add(boost::beast::http::verb::post, path,
            [this, enabled](const Request&, Response& response, const RouteParams& params)
                -> boost::asio::awaitable<void> {
                const auto id = params.find("id");
                const auto device = id == params.end() ? nullptr : devices_.getDeviceById(id->second);
                if (!device) {
                    writeJson(response, boost::beast::http::status::not_found,
                        {{"error", "Device not found"}});
                    co_return;
                }

                if (enabled) {
                    device->turnOn();
                }
                else {
                    device->turnOff();
                }
                writeJson(response, boost::beast::http::status::ok, device->toJson());
                co_return;
            });
    }

    DeviceManager& devices_;
    SensorManager& sensors_;
    bool routesRegistered_ = false;
};

}