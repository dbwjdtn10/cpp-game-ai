#include "behavior_tree/bt_node.h"
#include "behavior_tree/bt_action.h"
#include <iostream>

namespace gameai::bt {

// --- WaitNode ---

NodeStatus WaitNode::tick(Blackboard& bb) {
    float dt = bb.get_or<float>("dt", 0.016f);
    elapsed_ += dt;
    if (elapsed_ >= duration_) {
        elapsed_ = 0.0f;
        return NodeStatus::Success;
    }
    return NodeStatus::Running;
}

// --- LogNode ---

NodeStatus LogNode::tick(Blackboard& /*bb*/) {
    std::cout << "[BT Log] " << message_ << "\n";
    return NodeStatus::Success;
}

} // namespace gameai::bt
