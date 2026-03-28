#include "fsm/fsm.h"
#include <algorithm>

namespace gameai::fsm {

FSM::FSM() = default;

void FSM::add_state(std::unique_ptr<State> state) {
    std::string name = state->name();
    bool first = states_.empty();
    states_[name] = std::move(state);
    if (first) {
        current_state_ = states_[name].get();
        current_state_->on_enter();
    }
}

void FSM::add_transition(const std::string& from, const std::string& to,
                          TransitionCondition condition, int priority) {
    transitions_.push_back({from, to, std::move(condition), priority});
    // Sort by priority (higher first).
    std::sort(transitions_.begin(), transitions_.end(),
              [](const Transition& a, const Transition& b) {
                  return a.priority > b.priority;
              });
}

void FSM::set_initial_state(const std::string& name) {
    if (current_state_) current_state_->on_exit();
    current_state_ = states_[name].get();
    current_state_->on_enter();
}

void FSM::update(float dt) {
    if (!current_state_) return;

    // Check transitions from current state.
    for (auto& t : transitions_) {
        if (t.from_state == current_state_->name() && t.condition()) {
            transition_to(t.to_state);
            break;
        }
    }

    // Update current state.
    if (current_state_) current_state_->on_update(dt);
}

void FSM::transition_to(const std::string& name) {
    auto it = states_.find(name);
    if (it == states_.end()) return;

    if (debug_ && debug_os_) {
        *debug_os_ << "[FSM] " << current_state_->name() << " -> " << name << "\n";
    }

    current_state_->on_exit();
    current_state_ = it->second.get();
    current_state_->on_enter();
}

const std::string& FSM::current_state_name() const {
    static const std::string empty = "";
    return current_state_ ? current_state_->name() : empty;
}

bool FSM::has_state(const std::string& name) const {
    return states_.find(name) != states_.end();
}

void FSM::set_debug(bool enabled, std::ostream& os) {
    debug_ = enabled;
    debug_os_ = &os;
}

} // namespace gameai::fsm
