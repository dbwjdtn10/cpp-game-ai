#include "behavior_tree/bt_composite.h"
#include "behavior_tree/bt_decorator.h"
#include <random>

namespace gameai::bt {

// --- SequenceNode ---

NodeStatus SequenceNode::tick(Blackboard& bb) {
    while (current_child_ < children_.size()) {
        auto status = children_[current_child_]->tick(bb);
        if (status == NodeStatus::Running) return NodeStatus::Running;
        if (status == NodeStatus::Failure) {
            current_child_ = 0;
            return NodeStatus::Failure;
        }
        // Success: advance to next child.
        current_child_++;
    }
    current_child_ = 0;
    return NodeStatus::Success;
}

// --- SelectorNode ---

NodeStatus SelectorNode::tick(Blackboard& bb) {
    while (current_child_ < children_.size()) {
        auto status = children_[current_child_]->tick(bb);
        if (status == NodeStatus::Running) return NodeStatus::Running;
        if (status == NodeStatus::Success) {
            current_child_ = 0;
            return NodeStatus::Success;
        }
        // Failure: try next child.
        current_child_++;
    }
    current_child_ = 0;
    return NodeStatus::Failure;
}

// --- RandomSelectorNode ---

NodeStatus RandomSelectorNode::tick(Blackboard& bb) {
    if (children_.empty()) return NodeStatus::Failure;
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<size_t> dist(0, children_.size() - 1);
    return children_[dist(rng)]->tick(bb);
}

// --- InverterNode ---

NodeStatus InverterNode::tick(Blackboard& bb) {
    auto status = child_->tick(bb);
    if (status == NodeStatus::Success) return NodeStatus::Failure;
    if (status == NodeStatus::Failure) return NodeStatus::Success;
    return NodeStatus::Running;
}

// --- RepeaterNode ---

NodeStatus RepeaterNode::tick(Blackboard& bb) {
    auto status = child_->tick(bb);
    if (status == NodeStatus::Running) return NodeStatus::Running;

    current_count_++;
    if (max_count_ > 0 && current_count_ >= max_count_) {
        current_count_ = 0;
        return NodeStatus::Success;
    }
    return NodeStatus::Running;
}

void RepeaterNode::reset() {
    DecoratorNode::reset();
    current_count_ = 0;
}

// --- SucceederNode ---

NodeStatus SucceederNode::tick(Blackboard& bb) {
    child_->tick(bb);
    return NodeStatus::Success;
}

// --- UntilFailNode ---

NodeStatus UntilFailNode::tick(Blackboard& bb) {
    auto status = child_->tick(bb);
    if (status == NodeStatus::Failure) return NodeStatus::Success;
    return NodeStatus::Running;
}

} // namespace gameai::bt
