#pragma once

#include "bt_node.h"
#include "bt_composite.h"
#include "bt_decorator.h"
#include "bt_action.h"
#include <string>
#include <memory>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stack>
#include <functional>
#include <unordered_map>

namespace gameai::bt {

// BehaviorTree: manages the root node and blackboard.
class BehaviorTree {
public:
    BehaviorTree() = default;
    explicit BehaviorTree(BTNodePtr root) : root_(std::move(root)) {}

    void set_root(BTNodePtr root) { root_ = std::move(root); }

    NodeStatus tick() {
        if (!root_) return NodeStatus::Failure;
        return root_->tick(blackboard_);
    }

    void reset() {
        if (root_) root_->reset();
    }

    Blackboard& blackboard() { return blackboard_; }
    const Blackboard& blackboard() const { return blackboard_; }

    // Print tree structure for debugging.
    void print_tree(std::ostream& os = std::cout) const;

private:
    BTNodePtr root_;
    Blackboard blackboard_;

    void print_node(const BTNode* node, int depth, std::ostream& os) const;
};

// Simple XML-like parser for behavior tree configs.
// Supports: <sequence>, <selector>, <inverter>, <repeater count="N">,
//           <condition name="X">, <action name="X">, <log message="X">, <wait duration="X">
class BTXMLParser {
public:
    using ActionFactory = std::function<NodeStatus(Blackboard&)>;
    using ConditionFactory = std::function<bool(Blackboard&)>;

    // Register an action by name.
    void register_action(const std::string& name, ActionFactory factory);

    // Register a condition by name.
    void register_condition(const std::string& name, ConditionFactory factory);

    // Parse XML string to a behavior tree.
    BTNodePtr parse(const std::string& xml);

    // Parse from file.
    BTNodePtr parse_file(const std::string& filepath);

private:
    std::unordered_map<std::string, ActionFactory> actions_;
    std::unordered_map<std::string, ConditionFactory> conditions_;

    struct XMLToken {
        std::string tag;
        std::unordered_map<std::string, std::string> attributes;
        bool is_closing = false;
        bool is_self_closing = false;
    };

    std::vector<XMLToken> tokenize(const std::string& xml);
    BTNodePtr build_tree(const std::vector<XMLToken>& tokens, size_t& pos);
    std::string get_attr(const XMLToken& tok, const std::string& key,
                         const std::string& default_val = "") const;
};

} // namespace gameai::bt
