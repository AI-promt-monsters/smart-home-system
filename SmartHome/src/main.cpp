#include <chrono>
#include <iostream>
#include <thread>

#include <crow.h>

#include "../include/controller.h"
#include "../include/device.h"
#include "../include/sensor.h"

int main() {
    SmartHomeController controller;

    crow::SimpleApp app;

    // --- Проверка живости ---
    CROW_ROUTE(app, "/api/ping").methods("GET"_method)([] {
        return crow::json::wvalue{ { "status", "pong" } };
        });

    // --- Список устройств ---
    CROW_ROUTE(app, "/api/devices").methods("GET"_method)([&controller] {
        crow::json::wvalue::list list;
        for (const auto& d : controller.devices()) {
            crow::json::wvalue item;
            item["id"] = d->id();
            item["name"] = d->name();
            item["type"] = d->type();
            item["on"] = d->isOn();
            list.push_back(std::move(item));
        }
        return crow::json::wvalue(list);
        });

    // --- Вкл/выкл устройства ---
    CROW_ROUTE(app, "/api/devices/<uint>/toggle").methods("POST"_method)
        ([&controller](std::uint64_t id) {
        Device* d = controller.findDevice(id);
        if (!d) return crow::response(404, "device not found");
        d->isOn() ? d->turnOff() : d->turnOn();
        return crow::response(crow::json::wvalue{
            { "id", d->id() },{ "on", d->isOn() } });
            });

    // --- Список датчиков ---
    CROW_ROUTE(app, "/api/sensors").methods("GET"_method)([&controller] {
        crow::json::wvalue::list list;
        for (const auto& s : controller.sensors()) {
            crow::json::wvalue item;
            item["id"] = s->id();
            item["name"] = s->name();
            item["type"] = s->type();
            item["unit"] = s->unit();
            item["value"] = s->readValue();
            list.push_back(std::move(item));
        }
        return crow::json::wvalue(list);
        });

    // Фоновый тик дома: раз в секунду опрашиваем датчики и сценарии.
    std::thread home_loop([&controller] {
        while (true) {
            controller.tick();
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        });
    home_loop.detach();

    app.port(8080).multithreaded().run();
}