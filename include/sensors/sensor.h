#pragma once

#include <nlohmann/json.hpp>

#include <atomic>
#include <string>
#include <utility>

namespace smart_home {

class Sensor {
public:
    Sensor(std::string id, std::string name, std::string type)
        : id_(std::move(id)), name_(std::move(name)), type_(std::move(type)) {}

    virtual ~Sensor() = default;

    const std::string& getId() const noexcept { return id_; }
    const std::string& getName() const noexcept { return name_; }
    const std::string& getType() const noexcept { return type_; }

    bool isActive() const noexcept { return active_.load(); }
    void setActive(bool active) noexcept { active_.store(active); }

    virtual nlohmann::json getReading() const = 0;
    virtual std::string getUnit() const { return {}; }

    virtual nlohmann::json toJson() const {
        const bool active = isActive();
        nlohmann::json result = {
            {"id", id_},
            {"name", name_},
            {"type", type_},
            {"active", active},
            {"reading", nullptr}
        };

        if (active) {
            result["reading"] = getReading();
        }

        const auto unit = getUnit();
        if (!unit.empty()) {
            result["unit"] = unit;
        }

        return result;
    }

private:
    std::string id_;
    std::string name_;
    std::string type_;
    std::atomic_bool active_{true};
};

}