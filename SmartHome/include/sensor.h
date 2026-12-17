#pragma once

#include <cstdint>
#include <string>
#include <utility>

// Базовый класс всех датчиков.
// Договорённости для наследников:
//  - readValue() всегда возвращает double, даже для бинарных датчиков:
//    датчик движения возвращает 1.0 (движение есть) или 0.0 (нет).
//  - значения "эмулируются" внутри наследника, реального железа нет.
class Sensor {
public:
    explicit Sensor(std::string name)
        : id_(nextId_++), name_(std::move(name)) {
    }

    virtual ~Sensor() = default;

    Sensor(const Sensor&) = delete;
    Sensor& operator=(const Sensor&) = delete;

    std::uint64_t id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }

    bool isActive() const noexcept { return active_; }
    void setActive(bool active) noexcept { active_ = active; }

    // "temperature", "humidity", "motion", "light_sensor"
    virtual std::string type() const = 0;
    // Единица измерения для интерфейса: "°C", "%", "д/нет", "лк"
    virtual std::string unit() const = 0;
    // Текущее показание (эмулированное)
    virtual double readValue() const = 0;

private:
    static inline std::uint64_t nextId_ = 1;
    std::uint64_t id_;
    std::string name_;
    bool active_ = true;
};