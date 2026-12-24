#pragma once

#include "devices/device.h"

namespace smart_home {

    class Heater final : public Device {
    public:
        Heater(std::string id, std::string name)
            : Device(std::move(id), std::move(name), "heater") {
        }

        void turnOn() override {
            Device::turnOn();
            targetTemp_ = 22.0;
        }

        void turnOff() override {
            Device::turnOff();
        }

        double targetTemp() const noexcept { return targetTemp_; }
        void setTargetTemp(double temp) noexcept { targetTemp_ = temp; }

        nlohmann::json toJson() const override {
            auto j = Device::toJson();
            j["target_temp"] = targetTemp_;
            return j;
        }

    private:
        double targetTemp_ = 0.0;
    };

}