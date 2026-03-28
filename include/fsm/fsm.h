#pragma once

#include "state.h"
#include <unordered_map>
#include <vector>
#include <memory>
#include <string>
#include <iostream>

namespace gameai::fsm {

class FSM {
public:
    FSM();

    // Add a state. The first state added becomes the initial state.
    void add_state(std::unique_ptr<State> state);

    // Add a transition between states.
    void add_transition(const std::string& from, const std::string& to,
                        TransitionCondition condition, int priority = 0);

    // Set the initial state explicitly.
    void set_initial_state(const std::string& name);

    // Update the FSM: check transitions, then update current state.
    void update(float dt);

    // Get current state name.
    const std::string& current_state_name() const;

    // Check if the FSM has a state with the given name.
    bool has_state(const std::string& name) const;

    // Enable debug logging.
    void set_debug(bool enabled, std::ostream& os = std::cout);

private:
    std::unordered_map<std::string, std::unique_ptr<State>> states_;
    std::vector<Transition> transitions_;
    State* current_state_ = nullptr;
    bool debug_ = false;
    std::ostream* debug_os_ = &std::cout;

    void transition_to(const std::string& name);
};

} // namespace gameai::fsm
