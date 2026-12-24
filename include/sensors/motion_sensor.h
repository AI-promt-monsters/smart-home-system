#pragma once

#include "sensors/sensor.h"

#include <ctime>
#include <mutex>
#include <random>

namespace smart_home {

    class MotionSensor final : public Sensor {
    public:
        MotionSensor(std::string id, std::string name)
            : Sensor(std::move(id), std::move(name), "motion")
            , rng_(std::random_device{}()) {
        }

        nlohmann::json getReading() const override {
            std::lock_guard<std::mutex> lock(mutex_);

            const double probability = activityProbability();
            std::bernoulli_distribution dist(probability);

            return { {"motion", dist(rng_)} };
        }

        std::string getUnit() const override {
            return "";
        }

    private:
        static double activityProbability() {
            const std::time_t now = std::time(nullptr);
            std::tm localTm{};
#ifdef _WIN32
            localtime_s(&localTm, &now);
#else
            localtime_r(&now, &localTm);
#endif
            // ¬ часы активности (07:00Ц22:59) веро€тность 20%, ночью Ч 5%
            const bool isActiveHours = (localTm.tm_hour >= 7 && localTm.tm_hour < 23);
            return isActiveHours ? 0.20 : 0.05;
        }

        mutable std::mutex mutex_;
        mutable std::mt19937 rng_;
    };

} 