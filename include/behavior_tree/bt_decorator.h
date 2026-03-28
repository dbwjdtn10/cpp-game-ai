#pragma once

#include "bt_node.h"

namespace gameai::bt {

// Decorator: wraps a single child and modifies its result.
class DecoratorNode : public BTNode {
public:
    DecoratorNode(std::string name, BTNodePtr child)
        : BTNode(std::move(name)), child_(std::move(child)) {}

    void reset() override {
        if (child_) child_->reset();
    }

protected:
    BTNodePtr child_;
};

// Inverter: inverts Success <-> Failure, passes Running.
class InverterNode : public DecoratorNode {
public:
    InverterNode(BTNodePtr child)
        : DecoratorNode("Inverter", std::move(child)) {}

    NodeStatus tick(Blackboard& bb) override;
};

// Repeater: repeats child N times (0 = infinite).
class RepeaterNode : public DecoratorNode {
public:
    RepeaterNode(BTNodePtr child, int count = 0)
        : DecoratorNode("Repeater", std::move(child)), max_count_(count) {}

    NodeStatus tick(Blackboard& bb) override;
    void reset() override;

private:
    int max_count_;
    int current_count_ = 0;
};

// Succeeder: always returns Success regardless of child result.
class SucceederNode : public DecoratorNode {
public:
    SucceederNode(BTNodePtr child)
        : DecoratorNode("Succeeder", std::move(child)) {}

    NodeStatus tick(Blackboard& bb) override;
};

// UntilFail: repeats child until it fails.
class UntilFailNode : public DecoratorNode {
public:
    UntilFailNode(BTNodePtr child)
        : DecoratorNode("UntilFail", std::move(child)) {}

    NodeStatus tick(Blackboard& bb) override;
};

} // namespace gameai::bt
