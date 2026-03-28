#pragma once

#include <string>
#include <functional>
#include <memory>

namespace gameai::fsm {

// Forward declaration.
class FSM;

// Abstract base state.
class State {
public:
    explicit State(std::string name) : name_(std::move(name)) {}
    virtual ~State() = default;

    virtual void on_enter() {}
    virtual void on_update(float dt) = 0;
    virtual void on_exit() {}

    const std::string& name() const { return name_; }

private:
    std::string name_;
};

// Transition condition: returns true when the transition should fire.
using TransitionCondition = std::function<bool()>;

struct Transition {
    std::string from_state;
    std::string to_state;
    TransitionCondition condition;
    int priority = 0; // higher priority transitions are checked first
};

} // namespace gameai::fsm
