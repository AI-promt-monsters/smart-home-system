#pragma once

#include "devices/device.h"

namespace smart_home {

    class AirConditioner final : public Device {
    public:
        AirConditioner(std::string id, std::string name)
            : Device(std::move(id), std::move(name), "air_conditioner") {
        }

        void turnOn() override {
            Device::turnOn();
            mode_ = "cool";
        }

        void turnOff() override {
            Device::turnOff();
            mode_ = "off";
        }

        const std::string& mode() const noexcept { return mode_; }
        void setMode(std::string mode) { mode_ = std::move(mode); }

        nlohmann::json toJson() const override {
            auto j = Device::toJson();
            j["mode"] = mode_;
            return j;
        }

    private:
        std::string mode_ = "off";
    };

}