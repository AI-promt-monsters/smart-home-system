#pragma once

#include "sensors/sensor.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <mutex>
#include <random>

namespace smart_home {

    class HumiditySensor final : public Sensor {
    public:
        HumiditySensor(std::string id, std::string name)
            : Sensor(std::move(id), std::move(name), "humidity")
            , rng_(std::random_device{}()) {
        }

        nlohmann::json getReading() const override {
            std::lock_guard<std::mutex> lock(mutex_);

            const double target = dailyTarget();
            std::uniform_real_distribution<double> noise(-0.3, 0.3);

            value_ += (target - value_) * 0.05 + noise(rng_);
            value_ = std::clamp(value_, 0.0, 100.0);

            const double rounded = std::round(value_ * 10.0) / 10.0;
            return { {"value", rounded} };
        }

        std::string getUnit() const override {
            return "%";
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
            // ¬лажность выше ночью (~52%) и ниже днЄм (~38%)
            return 45.0 - 7.0 * std::sin((hour - 10.0) * kPi / 12.0);
        }

        mutable std::mutex mutex_;
        mutable std::mt19937 rng_;
        mutable double value_ = 45.0;
    };

}