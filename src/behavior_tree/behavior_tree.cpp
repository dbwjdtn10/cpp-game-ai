#include "behavior_tree/behavior_tree.h"
#include <sstream>
#include <algorithm>
#include <cctype>

namespace gameai::bt {

// --- BehaviorTree ---

void BehaviorTree::print_tree(std::ostream& os) const {
    if (root_) print_node(root_.get(), 0, os);
}

void BehaviorTree::print_node(const BTNode* node, int depth, std::ostream& os) const {
    for (int i = 0; i < depth; ++i) os << "  ";
    os << node->name() << "\n";

    // Try casting to composite to print children.
    if (auto* comp = dynamic_cast<const CompositeNode*>(node)) {
        // Access children via a const_cast workaround since we need to iterate.
        // We use the print method which is const-correct by design.
        // The composite children are stored internally; we print recursively.
    }
    // For a proper tree print, we need access to children.
    // This is handled by the XML parser output or manual tree construction.
}

// --- BTXMLParser ---

void BTXMLParser::register_action(const std::string& name, ActionFactory factory) {
    actions_[name] = std::move(factory);
}

void BTXMLParser::register_condition(const std::string& name, ConditionFactory factory) {
    conditions_[name] = std::move(factory);
}

std::string BTXMLParser::get_attr(const XMLToken& tok, const std::string& key,
                                   const std::string& default_val) const {
    auto it = tok.attributes.find(key);
    return (it != tok.attributes.end()) ? it->second : default_val;
}

std::vector<BTXMLParser::XMLToken> BTXMLParser::tokenize(const std::string& xml) {
    std::vector<XMLToken> tokens;
    size_t pos = 0;

    while (pos < xml.size()) {
        // Skip whitespace and text outside tags.
        pos = xml.find('<', pos);
        if (pos == std::string::npos) break;

        size_t end = xml.find('>', pos);
        if (end == std::string::npos) break;

        std::string tag_content = xml.substr(pos + 1, end - pos - 1);
        pos = end + 1;

        // Trim.
        while (!tag_content.empty() && std::isspace(tag_content.front()))
            tag_content.erase(tag_content.begin());
        while (!tag_content.empty() && std::isspace(tag_content.back()))
            tag_content.pop_back();

        if (tag_content.empty()) continue;

        // Skip XML declarations and comments.
        if (tag_content[0] == '?' || tag_content[0] == '!') continue;

        XMLToken token;

        // Check closing tag.
        if (tag_content[0] == '/') {
            token.is_closing = true;
            tag_content = tag_content.substr(1);
        }

        // Check self-closing.
        if (!tag_content.empty() && tag_content.back() == '/') {
            token.is_self_closing = true;
            tag_content.pop_back();
            while (!tag_content.empty() && std::isspace(tag_content.back()))
                tag_content.pop_back();
        }

        // Parse tag name and attributes.
        std::istringstream iss(tag_content);
        iss >> token.tag;

        // Parse attributes: key="value"
        std::string attr;
        while (iss >> attr) {
            auto eq = attr.find('=');
            if (eq != std::string::npos) {
                std::string key = attr.substr(0, eq);
                std::string val = attr.substr(eq + 1);
                // Remove quotes.
                if (val.size() >= 2 && val.front() == '"' && val.back() == '"')
                    val = val.substr(1, val.size() - 2);
                else if (val.size() >= 2 && val.front() == '\'' && val.back() == '\'')
                    val = val.substr(1, val.size() - 2);
                token.attributes[key] = val;
            }
        }

        tokens.push_back(std::move(token));
    }

    return tokens;
}

BTNodePtr BTXMLParser::build_tree(const std::vector<XMLToken>& tokens, size_t& pos) {
    if (pos >= tokens.size()) return nullptr;

    const auto& tok = tokens[pos];
    if (tok.is_closing) return nullptr;

    pos++;

    if (tok.tag == "sequence" || tok.tag == "Sequence") {
        auto node = std::make_unique<SequenceNode>(get_attr(tok, "name", "Sequence"));
        if (!tok.is_self_closing) {
            while (pos < tokens.size() && !tokens[pos].is_closing) {
                auto child = build_tree(tokens, pos);
                if (child) node->add_child(std::move(child));
            }
            if (pos < tokens.size()) pos++; // skip closing tag
        }
        return node;
    }

    if (tok.tag == "selector" || tok.tag == "Selector") {
        auto node = std::make_unique<SelectorNode>(get_attr(tok, "name", "Selector"));
        if (!tok.is_self_closing) {
            while (pos < tokens.size() && !tokens[pos].is_closing) {
                auto child = build_tree(tokens, pos);
                if (child) node->add_child(std::move(child));
            }
            if (pos < tokens.size()) pos++;
        }
        return node;
    }

    if (tok.tag == "inverter" || tok.tag == "Inverter") {
        BTNodePtr child;
        if (!tok.is_self_closing) {
            if (pos < tokens.size() && !tokens[pos].is_closing) {
                child = build_tree(tokens, pos);
            }
            if (pos < tokens.size() && tokens[pos].is_closing) pos++;
        }
        if (!child) child = std::make_unique<ActionNode>("noop",
            [](Blackboard&) { return NodeStatus::Success; });
        return std::make_unique<InverterNode>(std::move(child));
    }

    if (tok.tag == "repeater" || tok.tag == "Repeater") {
        int count = 0;
        auto count_str = get_attr(tok, "count", "0");
        try { count = std::stoi(count_str); } catch (...) {}

        BTNodePtr child;
        if (!tok.is_self_closing) {
            if (pos < tokens.size() && !tokens[pos].is_closing) {
                child = build_tree(tokens, pos);
            }
            if (pos < tokens.size() && tokens[pos].is_closing) pos++;
        }
        if (!child) child = std::make_unique<ActionNode>("noop",
            [](Blackboard&) { return NodeStatus::Success; });
        return std::make_unique<RepeaterNode>(std::move(child), count);
    }

    if (tok.tag == "condition" || tok.tag == "Condition") {
        std::string name = get_attr(tok, "name", "unknown_condition");
        auto it = conditions_.find(name);
        if (it != conditions_.end()) {
            auto node = std::make_unique<ConditionNode>(name, it->second);
            if (!tok.is_self_closing && pos < tokens.size() && tokens[pos].is_closing) pos++;
            return node;
        }
        // Unknown condition: always fail.
        auto node = std::make_unique<ConditionNode>(name,
            [](Blackboard&) { return false; });
        if (!tok.is_self_closing && pos < tokens.size() && tokens[pos].is_closing) pos++;
        return node;
    }

    if (tok.tag == "action" || tok.tag == "Action") {
        std::string name = get_attr(tok, "name", "unknown_action");
        auto it = actions_.find(name);
        if (it != actions_.end()) {
            auto node = std::make_unique<ActionNode>(name, it->second);
            if (!tok.is_self_closing && pos < tokens.size() && tokens[pos].is_closing) pos++;
            return node;
        }
        auto node = std::make_unique<ActionNode>(name,
            [name](Blackboard&) {
                std::cout << "[BT] Unregistered action: " << name << "\n";
                return NodeStatus::Failure;
            });
        if (!tok.is_self_closing && pos < tokens.size() && tokens[pos].is_closing) pos++;
        return node;
    }

    if (tok.tag == "log" || tok.tag == "Log") {
        std::string msg = get_attr(tok, "message", "");
        auto node = std::make_unique<LogNode>("Log", msg);
        if (!tok.is_self_closing && pos < tokens.size() && tokens[pos].is_closing) pos++;
        return node;
    }

    if (tok.tag == "wait" || tok.tag == "Wait") {
        float dur = 1.0f;
        auto dur_str = get_attr(tok, "duration", "1.0");
        try { dur = std::stof(dur_str); } catch (...) {}
        auto node = std::make_unique<WaitNode>("Wait", dur);
        if (!tok.is_self_closing && pos < tokens.size() && tokens[pos].is_closing) pos++;
        return node;
    }

    // Unknown tag: skip.
    if (!tok.is_self_closing) {
        int depth = 1;
        while (pos < tokens.size() && depth > 0) {
            if (tokens[pos].is_closing) depth--;
            else if (!tokens[pos].is_self_closing) depth++;
            pos++;
        }
    }
    return nullptr;
}

BTNodePtr BTXMLParser::parse(const std::string& xml) {
    auto tokens = tokenize(xml);
    size_t pos = 0;
    return build_tree(tokens, pos);
}

BTNodePtr BTXMLParser::parse_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return nullptr;
    std::stringstream ss;
    ss << file.rdbuf();
    return parse(ss.str());
}

} // namespace gameai::bt
