#pragma once

#include "automation/scenario.h"
#include "devices/device.h"
#include "devices/device_manager.h"
#include "sensors/sensor.h"
#include "sensors/sensor_manager.h"

#include <boost/asio.hpp>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace smart_home {

class ScenarioEngine {
public:
	ScenarioEngine() : timer_(ioContext_) {}
	ScenarioEngine(const ScenarioEngine&) = delete;
	ScenarioEngine& operator=(const ScenarioEngine&) = delete;

	~ScenarioEngine() {
		stop();
	}

	std::optional<Scenario> addScenario(Scenario scenario) {
		std::lock_guard<std::mutex> evaluationLock(evaluationMutex_);
		std::lock_guard<std::mutex> scenariosLock(scenariosMutex_);

		scenario.id_ = std::to_string(nextId_++);
		const auto id = scenario.id_;
		const auto [it, inserted] = scenarios_.emplace(id, std::move(scenario));
		if (!inserted) {
			return std::nullopt;
		}
		return it->second;
	}

	std::vector<Scenario> getScenarios() const {
		std::lock_guard<std::mutex> lock(scenariosMutex_);
		std::vector<Scenario> result;
		result.reserve(scenarios_.size());
		for (const auto& [id, scenario] : scenarios_) {
			result.push_back(scenario);
		}
		return result;
	}

	std::optional<Scenario> getScenarioById(const std::string& id) const {
		std::lock_guard<std::mutex> lock(scenariosMutex_);
		const auto it = scenarios_.find(id);
		if (it == scenarios_.end()) {
			return std::nullopt;
		}
		return it->second;
	}

	std::optional<Scenario> setScenarioEnabled(const std::string& id, bool enabled) {
		std::lock_guard<std::mutex> evaluationLock(evaluationMutex_);
		std::lock_guard<std::mutex> scenariosLock(scenariosMutex_);

		const auto it = scenarios_.find(id);
		if (it == scenarios_.end()) {
			return std::nullopt;
		}
		it->second.enabled_ = enabled;
		triggerStates_.erase(id);
		return it->second;
	}

	nlohmann::json getDeviceJson(const std::shared_ptr<Device>& device) {
		if (!device) {
			return nullptr;
		}
		std::lock_guard<std::mutex> lock(deviceActionMutex_);
		return device->toJson();
	}

	bool setDeviceState(const std::shared_ptr<Device>& device, bool enabled,
		std::optional<bool> requiredCurrentState = std::nullopt) {
		if (!device) {
			return false;
		}

		std::lock_guard<std::mutex> lock(deviceActionMutex_);
		const bool currentState = device->isEnabled();
		if ((requiredCurrentState && currentState != *requiredCurrentState)
			|| currentState == enabled) {
			return false;
		}
		if (enabled) {
			device->turnOn();
		}
		else {
			device->turnOff();
		}
		return true;
	}

	void evaluate(const std::vector<std::shared_ptr<Sensor>>& sensors,
		const std::vector<std::shared_ptr<Device>>& devices) {
		std::lock_guard<std::mutex> evaluationLock(evaluationMutex_);
		const auto scenarios = getScenarios();

		struct SensorReading {
			bool active = false;
			std::string type;
			nlohmann::json value;
		};
		std::map<std::string, SensorReading> readings;

		for (const auto& sensor : sensors) {
			if (!sensor || readings.contains(sensor->getId())) {
				continue;
			}

			SensorReading sample;
			sample.active = sensor->isActive();
			sample.type = sensor->getType();
			if (sample.active) {
				try {
					sample.value = sensor->getReading();
				}
				catch (const std::exception& exception) {
					std::cerr << "ScenarioEngine: failed to read sensor " << sensor->getId()
						<< ": " << exception.what() << '\n';
				}
			}
			readings.emplace(sensor->getId(), std::move(sample));
		}

		for (const auto& scenario : scenarios) {
			if (!scenario.isEnabled()) {
				triggerStates_.erase(scenario.getId());
				continue;
			}

			const auto readingIt = readings.find(scenario.getTrigger().sensorId);
			if (readingIt == readings.end() || !readingIt->second.active
				|| readingIt->second.value.is_discarded() || readingIt->second.value.is_null()) {
				triggerStates_.erase(scenario.getId());
				continue;
			}

			auto& state = triggerStates_[scenario.getId()];
			bool triggered = false;
			const auto& trigger = scenario.getTrigger();
			if (trigger.operation == ScenarioTriggerOperator::MotionDetected) {
				if (!readingIt->second.value.is_object()
					|| !readingIt->second.value.contains("motion")
					|| !readingIt->second.value["motion"].is_boolean()) {
					triggerStates_.erase(scenario.getId());
					continue;
				}

				const bool motion = readingIt->second.value["motion"].get<bool>();
				triggered = state.initialized ? (!state.previousMotion && motion) : motion;
				state.initialized = true;
				state.previousMotion = motion;
			}
			else {
				if (!readingIt->second.value.is_object()
					|| !readingIt->second.value.contains("value")
					|| !readingIt->second.value["value"].is_number()) {
					triggerStates_.erase(scenario.getId());
					continue;
				}

				const double current = readingIt->second.value["value"].get<double>();
				if (!std::isfinite(current) || !trigger.value) {
					triggerStates_.erase(scenario.getId());
					continue;
				}

				if (trigger.operation == ScenarioTriggerOperator::GreaterThanOrEqual) {
					triggered = state.initialized
						? state.previousValue < *trigger.value && current >= *trigger.value
						: current >= *trigger.value;
				}
				else {
					triggered = state.initialized
						? state.previousValue > *trigger.value && current <= *trigger.value
						: current <= *trigger.value;
				}
				state.initialized = true;
				state.previousValue = current;
			}

			if (triggered) {
				executeAction(scenario, devices);
			}
		}
	}

	void start(DeviceManager& deviceManager, SensorManager& sensorManager) {
		std::lock_guard<std::mutex> lock(lifecycleMutex_);
		if (started_) {
			return;
		}

		started_ = true;
		running_.store(true);
		scheduleEvaluation(deviceManager, sensorManager);
		worker_ = std::thread([this] {
			try {
				ioContext_.run();
			}
			catch (const std::exception& exception) {
				std::cerr << "ScenarioEngine: periodic evaluation stopped: "
					<< exception.what() << '\n';
			}
		});
	}

	void stop() noexcept {
		std::thread worker;
		{
			std::lock_guard<std::mutex> lock(lifecycleMutex_);
			if (!started_) {
				return;
			}
			running_.store(false);
			try {
				timer_.cancel();
			}
			catch (const boost::system::system_error& exception) {
				std::cerr << "ScenarioEngine: failed to cancel timer: " << exception.what() << '\n';
			}
			ioContext_.stop();
			worker = std::move(worker_);
		}
		if (worker.joinable()) {
			worker.join();
		}
	}

private:
	struct TriggerState {
		bool initialized = false;
		double previousValue = 0.0;
		bool previousMotion = false;
	};

	void executeAction(const Scenario& scenario,
		const std::vector<std::shared_ptr<Device>>& devices) {
		const auto& action = scenario.getAction();
		const bool desiredState = action.type == ScenarioActionType::TurnOn;
		for (const auto& device : devices) {
			if (!device) {
				continue;
			}

			const bool targetMatches = action.targetId
				? device->getId() == *action.targetId
				: action.targetType && device->getType() == *action.targetType;
			if (!targetMatches) {
				continue;
			}

			std::optional<bool> requiredState;
			if (scenario.getCondition()) {
				requiredState = *scenario.getCondition() == DeviceStateCondition::On;
			}
			setDeviceState(device, desiredState, requiredState);
		}
	}

	void scheduleEvaluation(DeviceManager& deviceManager, SensorManager& sensorManager) {
		timer_.expires_after(std::chrono::seconds(1));
		timer_.async_wait([this, &deviceManager, &sensorManager](const boost::system::error_code& error) {
			if (error || !running_.load()) {
				return;
			}

			try {
				evaluate(sensorManager.getAllSensors(), deviceManager.getAllDevices());
			}
			catch (const std::exception& exception) {
				std::cerr << "ScenarioEngine: evaluation failed: " << exception.what() << '\n';
			}

			if (running_.load()) {
				scheduleEvaluation(deviceManager, sensorManager);
			}
		});
	}

	mutable std::mutex scenariosMutex_;
	std::mutex evaluationMutex_;
	std::mutex deviceActionMutex_;
	std::map<std::string, Scenario> scenarios_;
	std::map<std::string, TriggerState> triggerStates_;
	std::uint64_t nextId_ = 1;

	boost::asio::io_context ioContext_;
	boost::asio::steady_timer timer_;
	std::thread worker_;
	std::mutex lifecycleMutex_;
	std::atomic_bool running_{false};
	bool started_ = false;
};

}
