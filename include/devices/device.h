#pragma once

#include <nlohmann/json.hpp>

#include <atomic>
#include <string>
#include <utility>

namespace smart_home {

class Device {
public:
    Device(std::string id, std::string name, std::string type)
        : id_(std::move(id)), name_(std::move(name)), type_(std::move(type)) {}

    virtual ~Device() = default;

    const std::string& getId() const noexcept { return id_; }
    const std::string& getName() const noexcept { return name_; }
    const std::string& getType() const noexcept { return type_; }

    bool isEnabled() const noexcept { return enabled_.load(); }
    void setEnabled(bool enabled) noexcept { enabled_.store(enabled); }
    virtual void turnOn() { setEnabled(true); }
    virtual void turnOff() { setEnabled(false); }
    virtual void toggle() { enabled_.store(!enabled_.load()); }

    virtual nlohmann::json toJson() const {
        return {
            {"id", id_},
            {"name", name_},
            {"type", type_},
            {"enabled", isEnabled()}
        };
    }

private:
    std::string id_;
    std::string name_;
    std::string type_;
    std::atomic_bool enabled_{false};
};

}