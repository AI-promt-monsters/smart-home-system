#pragma once

#include <cstdint>
#include <string>

class Sensor {
public:
    explicit Sensor(std::string name)
        : id_(nextId_++), name_(std::move(name)) {}

    virtual ~Sensor() = default;

    Sensor(const Sensor&) = default;
    Sensor& operator=(const Sensor&) = default;
    Sensor(Sensor&&) = default;
    Sensor& operator=(Sensor&&) = default;

    std::uint64_t id() const noexcept { return id_; }

    const std::string& name() const noexcept { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    bool isActive() const noexcept { return active_; }
    void setActive(bool active) noexcept { active_ = active; }

    // Общий интерфейс датчика — логика моделирования в наследниках
    virtual std::string type() const = 0;
    virtual std::string unit() const = 0;
    virtual double readValue() const = 0;

private:
    static inline std::uint64_t nextId_ = 1;
    std::uint64_t id_;
    std::string name_;
    bool active_ = true;
};