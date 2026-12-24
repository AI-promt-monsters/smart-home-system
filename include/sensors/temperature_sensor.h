#pragma once

#include "sensors/sensor.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <mutex>
#include <random>

namespace smart_home {

    class TemperatureSensor final : public Sensor {
    public:
        TemperatureSensor(std::string id, std::string name)
            : Sensor(std::move(id), std::move(name), "temperature")
            , rng_(std::random_device{}()) {
        }

        nlohmann::json getReading() const override {
            std::lock_guard<std::mutex> lock(mutex_);

            const double target = dailyTarget();
            std::uniform_real_distribution<double> noise(-0.3, 0.3);

            value_ += (target - value_) * 0.05 + noise(rng_);
            value_ = std::clamp(value_, 10.0, 40.0);

            const double rounded = std::round(value_ * 10.0) / 10.0;
            return { {"value", rounded} };
        }

        std::string getUnit() const override {
            return "\xC2\xB0" "C"; // "°C" в UTF-8
        }

    private:
        static double dailyTarget() {
            const std::time_t now = std::time(nullptr);
            std::tm localTm{};
#ifdef _WIN32
            localtime_s(&localTm, &now);
#else
            localtime_r(&now, &localTm);
#endif
            const double hour = localTm.tm_hour + localTm.tm_min / 60.0;
            constexpr double kPi = 3.14159265358979323846;
            // Плавная суточная волна: ~19.5°C под утро (04:00) и ~24.5°C днём (16:00)
            return 22.0 + 2.5 * std::sin((hour - 10.0) * kPi / 12.0);
        }

        mutable std::mutex mutex_;
        mutable std::mt19937 rng_;
        mutable double value_ = 22.0;
    };

} 