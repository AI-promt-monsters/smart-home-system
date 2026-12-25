#pragma once

#include "devices/device.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace smart_home {

class EnergyMeter {
public:
	static nlohmann::json summarize(const std::vector<std::shared_ptr<Device>>& devices) {
		std::int64_t totalWatts = 0;
		nlohmann::json perDevice = nlohmann::json::object();

		for (const auto& device : devices) {
			if (!device) {
				continue;
			}

			const std::int64_t watts = device->isEnabled() ? wattsForType(device->getType()) : 0;
			perDevice[device->getId()] = watts;
			totalWatts += watts;
		}

		return {
			{"total_watts", totalWatts},
			{"per_device", std::move(perDevice)}
		};
	}

private:
	static constexpr std::int64_t wattsForType(const std::string& type) noexcept {
		if (type == "light") return 10;
		if (type == "heater") return 1500;
		if (type == "air_conditioner") return 1200;
		if (type == "alarm") return 20;
		return 0;
	}
};

}
