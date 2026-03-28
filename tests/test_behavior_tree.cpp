#include "behavior_tree/behavior_tree.h"
#include <cassert>
#include <iostream>
#include <sstream>

using namespace gameai::bt;

void test_blackboard() {
    Blackboard bb;

    bb.set("health", 100.0f);
    assert(bb.has("health"));
    assert(bb.get<float>("health") == 100.0f);

    bb.set("name", std::string("enemy"));
    assert(bb.get<std::string>("name") == "enemy");

    assert(bb.get_or<int>("missing", 42) == 42);

    bb.remove("health");
    assert(!bb.has("health"));

    std::cout << "[PASS] test_blackboard\n";
}

void test_action_node() {
    Blackboard bb;
    int call_count = 0;

    ActionNode node("TestAction", [&](Blackboard&) {
        call_count++;
        return NodeStatus::Success;
    });

    assert(node.tick(bb) == NodeStatus::Success);
    assert(call_count == 1);

    std::cout << "[PASS] test_action_node\n";
}

void test_condition_node() {
    Blackboard bb;
    bb.set("flag", true);

    ConditionNode node("CheckFlag", [](Blackboard& b) {
        return b.get_or<bool>("flag", false);
    });

    assert(node.tick(bb) == NodeStatus::Success);

    bb.set("flag", false);
    assert(node.tick(bb) == NodeStatus::Failure);

    std::cout << "[PASS] test_condition_node\n";
}

void test_sequence() {
    Blackboard bb;
    int step = 0;

    auto seq = std::make_unique<SequenceNode>("TestSeq");
    seq->add_child(std::make_unique<ActionNode>("Step1", [&](Blackboard&) {
        step = 1;
        return NodeStatus::Success;
    }));
    seq->add_child(std::make_unique<ActionNode>("Step2", [&](Blackboard&) {
        step = 2;
        return NodeStatus::Success;
    }));
    seq->add_child(std::make_unique<ActionNode>("Step3", [&](Blackboard&) {
        step = 3;
        return NodeStatus::Success;
    }));

    assert(seq->tick(bb) == NodeStatus::Success);
    assert(step == 3);

    std::cout << "[PASS] test_sequence\n";
}

void test_sequence_failure() {
    Blackboard bb;

    auto seq = std::make_unique<SequenceNode>("TestSeq");
    seq->add_child(std::make_unique<ActionNode>("Pass", [](Blackboard&) {
        return NodeStatus::Success;
    }));
    seq->add_child(std::make_unique<ActionNode>("Fail", [](Blackboard&) {
        return NodeStatus::Failure;
    }));
    seq->add_child(std::make_unique<ActionNode>("Never", [](Blackboard&) {
        assert(false && "Should not reach here");
        return NodeStatus::Success;
    }));

    assert(seq->tick(bb) == NodeStatus::Failure);

    std::cout << "[PASS] test_sequence_failure\n";
}

void test_selector() {
    Blackboard bb;

    auto sel = std::make_unique<SelectorNode>("TestSel");
    sel->add_child(std::make_unique<ActionNode>("Fail1", [](Blackboard&) {
        return NodeStatus::Failure;
    }));
    sel->add_child(std::make_unique<ActionNode>("Succeed", [](Blackboard&) {
        return NodeStatus::Success;
    }));
    sel->add_child(std::make_unique<ActionNode>("Never", [](Blackboard&) {
        assert(false && "Should not reach here");
        return NodeStatus::Success;
    }));

    assert(sel->tick(bb) == NodeStatus::Success);

    std::cout << "[PASS] test_selector\n";
}

void test_inverter() {
    Blackboard bb;

    auto inv = std::make_unique<InverterNode>(
        std::make_unique<ActionNode>("Succeed", [](Blackboard&) {
            return NodeStatus::Success;
        })
    );

    assert(inv->tick(bb) == NodeStatus::Failure);

    auto inv2 = std::make_unique<InverterNode>(
        std::make_unique<ActionNode>("Fail", [](Blackboard&) {
            return NodeStatus::Failure;
        })
    );

    assert(inv2->tick(bb) == NodeStatus::Success);

    std::cout << "[PASS] test_inverter\n";
}

void test_repeater() {
    Blackboard bb;
    int count = 0;

    auto rep = std::make_unique<RepeaterNode>(
        std::make_unique<ActionNode>("Count", [&](Blackboard&) {
            count++;
            return NodeStatus::Success;
        }),
        3 // repeat 3 times
    );

    // Each tick processes one repetition.
    assert(rep->tick(bb) == NodeStatus::Running);
    assert(rep->tick(bb) == NodeStatus::Running);
    assert(rep->tick(bb) == NodeStatus::Success);
    assert(count == 3);

    std::cout << "[PASS] test_repeater\n";
}

void test_succeeder() {
    Blackboard bb;

    auto suc = std::make_unique<SucceederNode>(
        std::make_unique<ActionNode>("Fail", [](Blackboard&) {
            return NodeStatus::Failure;
        })
    );

    assert(suc->tick(bb) == NodeStatus::Success);

    std::cout << "[PASS] test_succeeder\n";
}

void test_complex_tree() {
    // Build a tree: enemy AI that patrols, chases if player detected, attacks if in range.
    Blackboard bb;
    bb.set("player_detected", false);
    bb.set("in_range", false);
    std::string last_action;

    auto root = std::make_unique<SelectorNode>("Root");

    // Attack sequence.
    auto attack_seq = std::make_unique<SequenceNode>("AttackSeq");
    attack_seq->add_child(std::make_unique<ConditionNode>("InRange",
        [](Blackboard& b) { return b.get_or<bool>("in_range", false); }));
    attack_seq->add_child(std::make_unique<ActionNode>("Attack",
        [&](Blackboard&) { last_action = "Attack"; return NodeStatus::Success; }));
    root->add_child(std::move(attack_seq));

    // Chase sequence.
    auto chase_seq = std::make_unique<SequenceNode>("ChaseSeq");
    chase_seq->add_child(std::make_unique<ConditionNode>("Detected",
        [](Blackboard& b) { return b.get_or<bool>("player_detected", false); }));
    chase_seq->add_child(std::make_unique<ActionNode>("Chase",
        [&](Blackboard&) { last_action = "Chase"; return NodeStatus::Success; }));
    root->add_child(std::move(chase_seq));

    // Patrol (always succeeds).
    root->add_child(std::make_unique<ActionNode>("Patrol",
        [&](Blackboard&) { last_action = "Patrol"; return NodeStatus::Success; }));

    BehaviorTree bt(std::move(root));

    // Test patrol.
    bt.tick();
    assert(last_action == "Patrol");

    // Test chase.
    bt.blackboard().set("player_detected", true);
    bt.tick();
    assert(last_action == "Chase");

    // Test attack.
    bt.blackboard().set("in_range", true);
    bt.tick();
    assert(last_action == "Attack");

    std::cout << "[PASS] test_complex_tree\n";
}

void test_xml_parser() {
    BTXMLParser parser;

    bool action_called = false;
    parser.register_action("DoSomething", [&](Blackboard&) {
        action_called = true;
        return NodeStatus::Success;
    });
    parser.register_condition("AlwaysTrue", [](Blackboard&) { return true; });

    std::string xml = R"(
        <sequence name="TestSeq">
            <condition name="AlwaysTrue" />
            <action name="DoSomething" />
        </sequence>
    )";

    auto root = parser.parse(xml);
    assert(root != nullptr);

    Blackboard bb;
    auto status = root->tick(bb);
    assert(status == NodeStatus::Success);
    assert(action_called);

    std::cout << "[PASS] test_xml_parser\n";
}

void test_xml_nested() {
    BTXMLParser parser;

    std::string result;
    parser.register_action("A", [&](Blackboard&) { result += "A"; return NodeStatus::Failure; });
    parser.register_action("B", [&](Blackboard&) { result += "B"; return NodeStatus::Success; });
    parser.register_action("C", [&](Blackboard&) { result += "C"; return NodeStatus::Success; });

    std::string xml = R"(
        <selector>
            <action name="A" />
            <sequence>
                <action name="B" />
                <action name="C" />
            </sequence>
        </selector>
    )";

    auto root = parser.parse(xml);
    Blackboard bb;
    auto status = root->tick(bb);

    assert(status == NodeStatus::Success);
    assert(result == "ABC"); // A fails, then B succeeds, then C succeeds.

    std::cout << "[PASS] test_xml_nested\n";
}

int main() {
    std::cout << "=== Behavior Tree Tests ===\n";
    test_blackboard();
    test_action_node();
    test_condition_node();
    test_sequence();
    test_sequence_failure();
    test_selector();
    test_inverter();
    test_repeater();
    test_succeeder();
    test_complex_tree();
    test_xml_parser();
    test_xml_nested();
    std::cout << "All behavior tree tests passed!\n";
    return 0;
}
