#pragma once

#include "devices/device.h"

namespace smart_home {

    class Alarm final : public Device {
    public:
        Alarm(std::string id, std::string name)
            : Device(std::move(id), std::move(name), "alarm") {
        }

        void turnOn() override {
            Device::turnOn();
            armed_ = true;
        }

        void turnOff() override {
            Device::turnOff();
            armed_ = false;
        }

        bool isArmed() const noexcept { return armed_; }

        nlohmann::json toJson() const override {
            auto j = Device::toJson();
            j["armed"] = armed_;
            return j;
        }

    private:
        bool armed_ = false;
    };

}