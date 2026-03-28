#pragma once

#include <string>
#include <memory>
#include <functional>
#include <any>
#include <unordered_map>

namespace gameai::bt {

enum class NodeStatus { Success, Failure, Running };

// Blackboard: shared data store for the behavior tree.
class Blackboard {
public:
    template <typename T>
    void set(const std::string& key, T value) {
        data_[key] = std::move(value);
    }

    template <typename T>
    T get(const std::string& key) const {
        return std::any_cast<T>(data_.at(key));
    }

    template <typename T>
    T get_or(const std::string& key, T default_val) const {
        auto it = data_.find(key);
        if (it == data_.end()) return default_val;
        try { return std::any_cast<T>(it->second); }
        catch (...) { return default_val; }
    }

    bool has(const std::string& key) const {
        return data_.find(key) != data_.end();
    }

    void remove(const std::string& key) { data_.erase(key); }

private:
    std::unordered_map<std::string, std::any> data_;
};

// Base node for behavior tree.
class BTNode {
public:
    explicit BTNode(std::string name = "Node") : name_(std::move(name)) {}
    virtual ~BTNode() = default;

    virtual NodeStatus tick(Blackboard& bb) = 0;
    virtual void reset() {}

    const std::string& name() const { return name_; }

protected:
    std::string name_;
};

using BTNodePtr = std::unique_ptr<BTNode>;

} // namespace gameai::bt
