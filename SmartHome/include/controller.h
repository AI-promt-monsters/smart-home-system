#pragma once

#include <memory>
#include <string>
#include <vector>

#include "device.h"
#include "sensor.h"

// Единый "мозг" умного дома. Владеет всеми устройствами и датчиками.
// REST-обработчики Crow НЕ хранят ничего сами, только дёргают контроллер.
class SmartHomeController {
public:
    // Регистрация. Контроллер забирает владение объектом.
    void addDevice(std::unique_ptr<Device> device);
    void addSensor(std::unique_ptr<Sensor> sensor);

    Device* findDevice(std::uint64_t id);
    Sensor* findSensor(std::uint64_t id);

    const std::vector<std::unique_ptr<Device>>& devices() const { return devices_; }
    const std::vector<std::unique_ptr<Sensor>>& sensors() const { return sensors_; }

    // Один "тик" дома: опросить датчики, выполнить сценарии.
    // Пока внутри захардкожен один сценарий для демонстрации,
    // потом вынесем в ScenarioEngine.
    void tick();

private:
    std::vector<std::unique_ptr<Device>> devices_;
    std::vector<std::unique_ptr<Sensor>> sensors_;
};