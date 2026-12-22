#pragma once

#include "devices/device_manager.h"
#include "sensors/sensor_manager.h"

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