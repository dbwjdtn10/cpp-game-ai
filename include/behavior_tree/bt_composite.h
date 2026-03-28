#pragma once

#include "bt_node.h"
#include <vector>

namespace gameai::bt {

// Composite node: has multiple children.
class CompositeNode : public BTNode {
public:
    using BTNode::BTNode;

    void add_child(BTNodePtr child) {
        children_.push_back(std::move(child));
    }

    void reset() override {
        for (auto& child : children_) child->reset();
        current_child_ = 0;
    }

protected:
    std::vector<BTNodePtr> children_;
    size_t current_child_ = 0;
};

// Sequence: runs children in order; fails if any child fails.
class SequenceNode : public CompositeNode {
public:
    explicit SequenceNode(std::string name = "Sequence")
        : CompositeNode(std::move(name)) {}

    NodeStatus tick(Blackboard& bb) override;
};

// Selector (Fallback): runs children in order; succeeds if any child succeeds.
class SelectorNode : public CompositeNode {
public:
    explicit SelectorNode(std::string name = "Selector")
        : CompositeNode(std::move(name)) {}

    NodeStatus tick(Blackboard& bb) override;
};

// RandomSelector: selects a random child each tick.
class RandomSelectorNode : public CompositeNode {
public:
    explicit RandomSelectorNode(std::string name = "RandomSelector")
        : CompositeNode(std::move(name)) {}

    NodeStatus tick(Blackboard& bb) override;
};

} // namespace gameai::bt
