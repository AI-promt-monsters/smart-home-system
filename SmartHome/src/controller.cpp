#include "../include/controller.h"

#include <algorithm>

void SmartHomeController::addDevice(std::unique_ptr<Device> device) {
    devices_.push_back(std::move(device));
}

void SmartHomeController::addSensor(std::unique_ptr<Sensor> sensor) {
    sensors_.push_back(std::move(sensor));
}

Device* SmartHomeController::findDevice(std::uint64_t id) {
    auto it = std::find_if(devices_.begin(), devices_.end(),
        [id](const auto& d) { return d->id() == id; });
    return it == devices_.end() ? nullptr : it->get();
}

Sensor* SmartHomeController::findSensor(std::uint64_t id) {
    auto it = std::find_if(sensors_.begin(), sensors_.end(),
        [id](const auto& s) { return s->id() == id; });
    return it == sensors_.end() ? nullptr : it->get();
}

void SmartHomeController::tick() {
    // TODO: ScenarioEngine. Демонстрационный сценарий:
    // средняя температура > 28 -> включить все кондиционеры.
    double tempSum = 0.0;
    int tempCount = 0;
    for (const auto& s : sensors_) {
        if (s->type() == "temperature") {
            tempSum += s->readValue();
            ++tempCount;
        }
    }
    if (tempCount > 0 && tempSum / tempCount > 28.0) {
        for (const auto& d : devices_) {
            if (d->type() == "air_conditioner") {
                d->turnOn();
            }
        }
    }
}