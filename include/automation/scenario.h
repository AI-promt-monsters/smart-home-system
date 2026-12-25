#pragma once

#include <nlohmann/json.hpp>

#include <cmath>
#include <optional>
#include <string>
#include <utility>

namespace smart_home {

enum class ScenarioTriggerOperator {
    GreaterThanOrEqual,
    LessThanOrEqual,
    MotionDetected
};

enum class ScenarioActionType {
    TurnOn,
    TurnOff
};

enum class DeviceStateCondition {
    On,
    Off
};

struct ScenarioTrigger {
    std::string sensorId;
    ScenarioTriggerOperator operation;
    std::optional<double> value;
};

struct ScenarioAction {
    ScenarioActionType type;
    std::optional<std::string> targetId;
    std::optional<std::string> targetType;
};

class Scenario {
public:
    static std::optional<Scenario> fromJson(const nlohmann::json& json, std::string& error) {
        if (!json.is_object()) {
            error = "Scenario must be a JSON object";
            return std::nullopt;
        }

        const auto nameIt = json.find("name");
        if (nameIt == json.end() || !nameIt->is_string() || nameIt->get<std::string>().empty()) {
            error = "Field 'name' must be a non-empty string";
            return std::nullopt;
        }

        bool enabled = true;
        const auto enabledIt = json.find("enabled");
        if (enabledIt != json.end()) {
            if (!enabledIt->is_boolean()) {
                error = "Field 'enabled' must be a boolean";
                return std::nullopt;
            }
            enabled = enabledIt->get<bool>();
        }

        const auto triggerIt = json.find("trigger");
        if (triggerIt == json.end() || !triggerIt->is_object()) {
            error = "Field 'trigger' must be an object";
            return std::nullopt;
        }

        const auto sensorIdIt = triggerIt->find("sensor_id");
        if (sensorIdIt == triggerIt->end() || !sensorIdIt->is_string()
            || sensorIdIt->get<std::string>().empty()) {
            error = "Trigger field 'sensor_id' must be a non-empty string";
            return std::nullopt;
        }

        const auto operatorIt = triggerIt->find("operator");
        if (operatorIt == triggerIt->end() || !operatorIt->is_string()) {
            error = "Trigger field 'operator' must be a string";
            return std::nullopt;
        }

        ScenarioTrigger trigger;
        trigger.sensorId = sensorIdIt->get<std::string>();
        const auto operation = operatorIt->get<std::string>();
        if (operation == ">=") {
            trigger.operation = ScenarioTriggerOperator::GreaterThanOrEqual;
            const auto valueIt = triggerIt->find("value");
            if (valueIt == triggerIt->end() || !valueIt->is_number()) {
                error = "Numeric trigger requires a numeric 'value'";
                return std::nullopt;
            }
            const double value = valueIt->get<double>();
            if (!std::isfinite(value)) {
                error = "Trigger 'value' must be finite";
                return std::nullopt;
            }
            trigger.value = value;
        }
        else if (operation == "<=") {
            trigger.operation = ScenarioTriggerOperator::LessThanOrEqual;
            const auto valueIt = triggerIt->find("value");
            if (valueIt == triggerIt->end() || !valueIt->is_number()) {
                error = "Numeric trigger requires a numeric 'value'";
                return std::nullopt;
            }
            const double value = valueIt->get<double>();
            if (!std::isfinite(value)) {
                error = "Trigger 'value' must be finite";
                return std::nullopt;
            }
            trigger.value = value;
        }
        else if (operation == "motion_detected") {
            trigger.operation = ScenarioTriggerOperator::MotionDetected;
            if (triggerIt->contains("value")) {
                error = "Motion trigger does not accept 'value'";
                return std::nullopt;
            }
        }
        else {
            error = "Unknown trigger operator: " + operation;
            return std::nullopt;
        }

        const auto actionIt = json.find("action");
        if (actionIt == json.end() || !actionIt->is_object()) {
            error = "Field 'action' must be an object";
            return std::nullopt;
        }

        const auto actionTypeIt = actionIt->find("type");
        if (actionTypeIt == actionIt->end() || !actionTypeIt->is_string()) {
            error = "Action field 'type' must be a string";
            return std::nullopt;
        }

        ScenarioAction action;
        const auto actionType = actionTypeIt->get<std::string>();
        if (actionType == "turn_on") {
            action.type = ScenarioActionType::TurnOn;
        }
        else if (actionType == "turn_off") {
            action.type = ScenarioActionType::TurnOff;
        }
        else {
            error = "Unknown action type: " + actionType;
            return std::nullopt;
        }

        const bool hasTargetId = actionIt->contains("target_id");
        const bool hasTargetType = actionIt->contains("target_type");
        if (hasTargetId == hasTargetType) {
            error = "Action must contain exactly one of 'target_id' or 'target_type'";
            return std::nullopt;
        }

        if (hasTargetId) {
            const auto target = actionIt->find("target_id");
            if (!target->is_string() || target->get<std::string>().empty()) {
                error = "Action field 'target_id' must be a non-empty string";
                return std::nullopt;
            }
            action.targetId = target->get<std::string>();
        }
        else {
            const auto target = actionIt->find("target_type");
            if (!target->is_string() || target->get<std::string>().empty()) {
                error = "Action field 'target_type' must be a non-empty string";
                return std::nullopt;
            }
            action.targetType = target->get<std::string>();
        }

        std::optional<DeviceStateCondition> condition;
        const auto conditionIt = json.find("condition");
        if (conditionIt != json.end()) {
            if (!conditionIt->is_object()) {
                error = "Field 'condition' must be an object";
                return std::nullopt;
            }

            const auto stateIt = conditionIt->find("device_state");
            if (stateIt == conditionIt->end() || !stateIt->is_string()) {
                error = "Condition field 'device_state' must be 'on' or 'off'";
                return std::nullopt;
            }

            const auto state = stateIt->get<std::string>();
            if (state == "on") {
                condition = DeviceStateCondition::On;
            }
            else if (state == "off") {
                condition = DeviceStateCondition::Off;
            }
            else {
                error = "Condition field 'device_state' must be 'on' or 'off'";
                return std::nullopt;
            }
        }

        error.clear();
        return Scenario("", nameIt->get<std::string>(), enabled, std::move(trigger),
            std::move(action), condition);
    }

    nlohmann::json toJson() const {
        nlohmann::json triggerJson = {
            {"sensor_id", trigger_.sensorId},
            {"operator", operatorToString(trigger_.operation)}
        };
        if (trigger_.value) {
            triggerJson["value"] = *trigger_.value;
        }

        nlohmann::json actionJson = {
            {"type", action_.type == ScenarioActionType::TurnOn ? "turn_on" : "turn_off"}
        };
        if (action_.targetId) {
            actionJson["target_id"] = *action_.targetId;
        }
        else {
            actionJson["target_type"] = *action_.targetType;
        }

        nlohmann::json result = {
            {"id", id_},
            {"name", name_},
            {"enabled", enabled_},
            {"trigger", std::move(triggerJson)},
            {"action", std::move(actionJson)}
        };
        if (condition_) {
            result["condition"] = {{"device_state", *condition_ == DeviceStateCondition::On ? "on" : "off"}};
        }
        return result;
    }

    const std::string& getId() const noexcept { return id_; }
    const std::string& getName() const noexcept { return name_; }
    bool isEnabled() const noexcept { return enabled_; }
    const ScenarioTrigger& getTrigger() const noexcept { return trigger_; }
    const ScenarioAction& getAction() const noexcept { return action_; }
    const std::optional<DeviceStateCondition>& getCondition() const noexcept { return condition_; }

private:
    Scenario(std::string id, std::string name, bool enabled, ScenarioTrigger trigger,
        ScenarioAction action, std::optional<DeviceStateCondition> condition)
        : id_(std::move(id)), name_(std::move(name)), enabled_(enabled),
          trigger_(std::move(trigger)), action_(std::move(action)), condition_(condition) {}

    static const char* operatorToString(ScenarioTriggerOperator operation) noexcept {
        switch (operation) {
        case ScenarioTriggerOperator::GreaterThanOrEqual: return ">=";
        case ScenarioTriggerOperator::LessThanOrEqual: return "<=";
        case ScenarioTriggerOperator::MotionDetected: return "motion_detected";
        }
        return "";
    }

    std::string id_;
    std::string name_;
    bool enabled_;
    ScenarioTrigger trigger_;
    ScenarioAction action_;
    std::optional<DeviceStateCondition> condition_;

    friend class ScenarioEngine;
};

}