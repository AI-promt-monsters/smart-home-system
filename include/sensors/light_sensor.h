#pragma once

#include "sensors/sensor.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <mutex>
#include <random>

namespace smart_home {

    class LightSensor final : public Sensor {
    public:
        LightSensor(std::string id, std::string name)
            : Sensor(std::move(id), std::move(name), "light")
            , rng_(std::random_device{}()) {
        }

        nlohmann::json getReading() const override {
            std::lock_guard<std::mutex> lock(mutex_);

            const double target = dailyTarget();
            std::uniform_real_distribution<double> noise(-0.3, 0.3);

            value_ += (target - value_) * 0.05 + noise(rng_);
            value_ = std::clamp(value_, 0.0, 1000.0);

            const double rounded = std::round(value_ * 10.0) / 10.0;
            return { {"value", rounded} };
        }

        std::string getUnit() const override {
            return "\xD0\xBB\xD0\xBA"; // "лк" в UTF-8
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
            if (hour < 6.0 || hour > 20.0) {
                return 20.0; // ночной фон
            }
            constexpr double kPi = 3.14159265358979323846;
            // Пик естественного освещения около 13:00 (~500 лк)
            return 20.0 + 480.0 * std::sin((hour - 6.0) * kPi / 14.0);
        }

        mutable std::mutex mutex_;
        mutable std::mt19937 rng_;
        mutable double value_ = 250.0;
    };

} 