#pragma once

#include "sensors/sensor.h"

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace smart_home {

class SensorManager {
public:
    bool registerSensor(std::shared_ptr<Sensor> sensor) {
        if (!sensor || sensor->getId().empty()) {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        return sensors_.emplace(sensor->getId(), std::move(sensor)).second;
    }

    std::vector<std::shared_ptr<Sensor>> getAllSensors() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::shared_ptr<Sensor>> result;
        result.reserve(sensors_.size());
        for (const auto& [id, sensor] : sensors_) {
            result.push_back(sensor);
        }
        return result;
    }

    std::shared_ptr<Sensor> getSensorById(const std::string& id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = sensors_.find(id);
        return it == sensors_.end() ? nullptr : it->second;
    }

    bool removeSensor(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return sensors_.erase(id) != 0;
    }

private:
    mutable std::mutex mutex_;
    std::map<std::string, std::shared_ptr<Sensor>> sensors_;
};

}