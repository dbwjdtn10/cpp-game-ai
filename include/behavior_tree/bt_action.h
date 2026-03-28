#pragma once

#include "bt_node.h"
#include <functional>

namespace gameai::bt {

// Condition node: evaluates a predicate.
class ConditionNode : public BTNode {
public:
    using Predicate = std::function<bool(Blackboard&)>;

    ConditionNode(std::string name, Predicate pred)
        : BTNode(std::move(name)), predicate_(std::move(pred)) {}

    NodeStatus tick(Blackboard& bb) override {
        return predicate_(bb) ? NodeStatus::Success : NodeStatus::Failure;
    }

private:
    Predicate predicate_;
};

// Action node: executes a callback.
class ActionNode : public BTNode {
public:
    using Action = std::function<NodeStatus(Blackboard&)>;

    ActionNode(std::string name, Action action)
        : BTNode(std::move(name)), action_(std::move(action)) {}

    NodeStatus tick(Blackboard& bb) override {
        return action_(bb);
    }

private:
    Action action_;
};

// Wait node: returns Running for a duration, then Success.
class WaitNode : public BTNode {
public:
    WaitNode(std::string name, float duration)
        : BTNode(std::move(name)), duration_(duration) {}

    NodeStatus tick(Blackboard& bb) override;
    void reset() override { elapsed_ = 0.0f; }

private:
    float duration_;
    float elapsed_ = 0.0f;
};

// Log node: prints a message and returns Success.
class LogNode : public BTNode {
public:
    LogNode(std::string name, std::string message)
        : BTNode(std::move(name)), message_(std::move(message)) {}

    NodeStatus tick(Blackboard& bb) override;

private:
    std::string message_;
};

} // namespace gameai::bt
