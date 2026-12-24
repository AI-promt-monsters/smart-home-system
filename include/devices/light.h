#pragma once

#include "devices/device.h"

namespace smart_home {

    class Light final : public Device {
    public:
        Light(std::string id, std::string name)
            : Device(std::move(id), std::move(name), "light") {
        }

        void turnOn() override {
            Device::turnOn();
            brightness_ = 80;
        }

        void turnOff() override {
            Device::turnOff();
            brightness_ = 0;
        }

        int brightness() const noexcept { return brightness_; }

        nlohmann::json toJson() const override {
            auto j = Device::toJson();
            j["brightness"] = brightness_;
            return j;
        }

    private:
        int brightness_ = 0;
    };

}