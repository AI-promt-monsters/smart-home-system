#pragma once

#include <cstdint>
#include <string>
#include <utility>

// Базовый класс всех управляемых устройств (лампа, кондиционер, сигнализация...).
// Хранит общее: id, имя, состояние вкл/выкл.
class Device {
public:
    explicit Device(std::string name)
        : id_(nextId_++), name_(std::move(name)) {
    }

    virtual ~Device() = default;

    // Копирование запрещено: у копии остался бы чужой id.
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    std::uint64_t id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }

    bool isOn() const noexcept { return on_; }
    virtual void turnOn() { on_ = true; }
    virtual void turnOff() { on_ = false; }

    // Что это за устройство: "light", "air_conditioner", "alarm"...
    virtual std::string type() const = 0;

private:
    static inline std::uint64_t nextId_ = 1;
    std::uint64_t id_;
    std::string name_;

protected:
    bool on_ = false;
};