#pragma once

#include "devices/device.h"

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace smart_home {

class DeviceManager {
public:
    bool registerDevice(std::shared_ptr<Device> device) {
        if (!device || device->getId().empty()) {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        return devices_.emplace(device->getId(), std::move(device)).second;
    }

    std::vector<std::shared_ptr<Device>> getAllDevices() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::shared_ptr<Device>> result;
        result.reserve(devices_.size());
        for (const auto& [id, device] : devices_) {
            result.push_back(device);
        }
        return result;
    }

    std::shared_ptr<Device> getDeviceById(const std::string& id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = devices_.find(id);
        return it == devices_.end() ? nullptr : it->second;
    }

    bool removeDevice(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return devices_.erase(id) != 0;
    }

private:
    mutable std::mutex mutex_;
    std::map<std::string, std::shared_ptr<Device>> devices_;
};

}