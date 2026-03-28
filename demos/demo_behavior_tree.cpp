#include "behavior_tree/behavior_tree.h"
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace gameai::bt;

// Enemy context stored in blackboard keys:
// "enemy_x", "enemy_y", "enemy_hp", "enemy_max_hp",
// "player_x", "player_y", "dt",
// "attack_range", "detection_range", "speed"

float distance(Blackboard& bb) {
    float ex = bb.get_or<float>("enemy_x", 0.0f);
    float ey = bb.get_or<float>("enemy_y", 0.0f);
    float px = bb.get_or<float>("player_x", 0.0f);
    float py = bb.get_or<float>("player_y", 0.0f);
    float dx = px - ex, dy = py - ey;
    return std::sqrt(dx * dx + dy * dy);
}

BTNodePtr build_enemy_bt() {
    // Root: Selector (try each behavior in priority order).
    auto root = std::make_unique<SelectorNode>("Root");

    // 1. Death check.
    {
        auto seq = std::make_unique<SequenceNode>("DeathSequence");
        seq->add_child(std::make_unique<ConditionNode>("IsDead",
            [](Blackboard& bb) { return bb.get_or<float>("enemy_hp", 100.0f) <= 0.0f; }));
        seq->add_child(std::make_unique<ActionNode>("Die",
            [](Blackboard& /*bb*/) {
                std::cout << "  [Enemy] I am dead.\n";
                return NodeStatus::Success;
            }));
        root->add_child(std::move(seq));
    }

    // 2. Flee when low HP.
    {
        auto seq = std::make_unique<SequenceNode>("FleeSequence");
        seq->add_child(std::make_unique<ConditionNode>("IsLowHP",
            [](Blackboard& bb) {
                float hp = bb.get_or<float>("enemy_hp", 100.0f);
                return hp > 0.0f && hp < 20.0f;
            }));
        seq->add_child(std::make_unique<ActionNode>("Flee",
            [](Blackboard& bb) {
                float ex = bb.get_or<float>("enemy_x", 0.0f);
                float ey = bb.get_or<float>("enemy_y", 0.0f);
                float px = bb.get_or<float>("player_x", 0.0f);
                float py = bb.get_or<float>("player_y", 0.0f);
                float dt = bb.get_or<float>("dt", 0.1f);
                float speed = bb.get_or<float>("speed", 3.0f);

                float dx = ex - px, dy = ey - py;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > 0.01f) {
                    ex += (dx / dist) * speed * dt;
                    ey += (dy / dist) * speed * dt;
                    bb.set("enemy_x", ex);
                    bb.set("enemy_y", ey);
                }
                // Heal slowly.
                float hp = bb.get_or<float>("enemy_hp", 0.0f) + 3.0f * dt;
                float max_hp = bb.get_or<float>("enemy_max_hp", 100.0f);
                if (hp > max_hp) hp = max_hp;
                bb.set("enemy_hp", hp);
                std::cout << "  [Enemy] Fleeing! HP=" << std::fixed << std::setprecision(1) << hp << "\n";
                return NodeStatus::Success;
            }));
        root->add_child(std::move(seq));
    }

    // 3. Attack when in range.
    {
        auto seq = std::make_unique<SequenceNode>("AttackSequence");
        seq->add_child(std::make_unique<ConditionNode>("InAttackRange",
            [](Blackboard& bb) {
                float range = bb.get_or<float>("attack_range", 2.0f);
                return distance(bb) <= range;
            }));
        seq->add_child(std::make_unique<ActionNode>("Attack",
            [](Blackboard& /*bb*/) {
                std::cout << "  [Enemy] Attacking player!\n";
                return NodeStatus::Success;
            }));
        root->add_child(std::move(seq));
    }

    // 4. Chase when player detected.
    {
        auto seq = std::make_unique<SequenceNode>("ChaseSequence");
        seq->add_child(std::make_unique<ConditionNode>("PlayerDetected",
            [](Blackboard& bb) {
                float range = bb.get_or<float>("detection_range", 10.0f);
                return distance(bb) <= range;
            }));
        seq->add_child(std::make_unique<ActionNode>("Chase",
            [](Blackboard& bb) {
                float ex = bb.get_or<float>("enemy_x", 0.0f);
                float ey = bb.get_or<float>("enemy_y", 0.0f);
                float px = bb.get_or<float>("player_x", 0.0f);
                float py = bb.get_or<float>("player_y", 0.0f);
                float dt = bb.get_or<float>("dt", 0.1f);
                float speed = bb.get_or<float>("speed", 2.0f);

                float dx = px - ex, dy = py - ey;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > 0.01f) {
                    ex += (dx / dist) * speed * dt;
                    ey += (dy / dist) * speed * dt;
                    bb.set("enemy_x", ex);
                    bb.set("enemy_y", ey);
                }
                std::cout << "  [Enemy] Chasing player. Dist=" << std::fixed << std::setprecision(1) << dist << "\n";
                return NodeStatus::Success;
            }));
        root->add_child(std::move(seq));
    }

    // 5. Patrol (default behavior).
    {
        auto patrol = std::make_unique<ActionNode>("Patrol",
            [](Blackboard& bb) {
                float ex = bb.get_or<float>("enemy_x", 0.0f);
                float dt = bb.get_or<float>("dt", 0.1f);
                float speed = bb.get_or<float>("speed", 2.0f);
                bool forward = bb.get_or<bool>("patrol_forward", true);

                float target = forward ? 5.0f : -5.0f;
                float diff = target - ex;
                if (std::abs(diff) < 0.5f) {
                    bb.set("patrol_forward", !forward);
                } else {
                    float dir = (diff > 0) ? 1.0f : -1.0f;
                    ex += dir * speed * dt;
                    bb.set("enemy_x", ex);
                }
                std::cout << "  [Enemy] Patrolling. x=" << std::fixed << std::setprecision(1) << ex << "\n";
                return NodeStatus::Success;
            });
        root->add_child(std::move(patrol));
    }

    return root;
}

void run_programmatic_demo() {
    std::cout << "=== Behavior Tree Demo (Programmatic) ===\n\n";

    BehaviorTree bt(build_enemy_bt());
    auto& bb = bt.blackboard();

    // Initialize.
    bb.set("enemy_x", 0.0f);
    bb.set("enemy_y", 0.0f);
    bb.set("enemy_hp", 100.0f);
    bb.set("enemy_max_hp", 100.0f);
    bb.set("player_x", 20.0f);
    bb.set("player_y", 0.0f);
    bb.set("dt", 0.5f);
    bb.set("speed", 2.0f);
    bb.set("attack_range", 2.0f);
    bb.set("detection_range", 10.0f);
    bb.set("patrol_forward", true);

    float time = 0.0f;
    float dt = 0.5f;

    // Phase 1: Patrol (player far).
    std::cout << "--- Phase 1: Patrol ---\n";
    for (int i = 0; i < 8; ++i) {
        std::cout << "[t=" << std::fixed << std::setprecision(1) << time << "] ";
        bt.tick();
        time += dt;
    }

    // Phase 2: Player approaches.
    std::cout << "\n--- Phase 2: Player approaches ---\n";
    bb.set("player_x", 6.0f);
    for (int i = 0; i < 8; ++i) {
        std::cout << "[t=" << std::fixed << std::setprecision(1) << time << "] ";
        bt.tick();
        time += dt;
    }

    // Phase 3: Enemy takes damage.
    std::cout << "\n--- Phase 3: Enemy wounded ---\n";
    bb.set("enemy_hp", 15.0f);
    for (int i = 0; i < 6; ++i) {
        std::cout << "[t=" << std::fixed << std::setprecision(1) << time << "] ";
        bt.tick();
        time += dt;
    }

    // Phase 4: Enemy dies.
    std::cout << "\n--- Phase 4: Enemy dies ---\n";
    bb.set("enemy_hp", 0.0f);
    std::cout << "[t=" << std::fixed << std::setprecision(1) << time << "] ";
    bt.tick();
}

void run_xml_demo() {
    std::cout << "\n\n=== Behavior Tree Demo (XML Loaded) ===\n\n";

    BTXMLParser parser;

    // Register actions.
    parser.register_action("Patrol", [](Blackboard& /*bb*/) {
        std::cout << "  [XML-Enemy] Patrolling...\n";
        return NodeStatus::Success;
    });
    parser.register_action("Chase", [](Blackboard& /*bb*/) {
        std::cout << "  [XML-Enemy] Chasing player!\n";
        return NodeStatus::Success;
    });
    parser.register_action("MeleeAttack", [](Blackboard& /*bb*/) {
        std::cout << "  [XML-Enemy] Melee attack!\n";
        return NodeStatus::Success;
    });
    parser.register_action("RangedAttack", [](Blackboard& /*bb*/) {
        std::cout << "  [XML-Enemy] Ranged attack!\n";
        return NodeStatus::Success;
    });
    parser.register_action("Flee", [](Blackboard& /*bb*/) {
        std::cout << "  [XML-Enemy] Fleeing!\n";
        return NodeStatus::Success;
    });
    parser.register_action("Heal", [](Blackboard& /*bb*/) {
        std::cout << "  [XML-Enemy] Healing!\n";
        return NodeStatus::Success;
    });

    parser.register_condition("PlayerDetected", [](Blackboard& bb) {
        return bb.get_or<bool>("player_visible", false);
    });
    parser.register_condition("InMeleeRange", [](Blackboard& bb) {
        return bb.get_or<float>("distance", 99.0f) < 2.0f;
    });
    parser.register_condition("InRangedRange", [](Blackboard& bb) {
        return bb.get_or<float>("distance", 99.0f) < 10.0f;
    });
    parser.register_condition("IsLowHP", [](Blackboard& bb) {
        return bb.get_or<float>("hp", 100.0f) < 30.0f;
    });

    // Try loading from file first, fall back to inline XML.
    auto root = parser.parse_file("data/bt_configs/melee_enemy.xml");
    if (!root) {
        std::cout << "(XML file not found, using inline XML)\n";
        std::string xml = R"(
            <selector name="MeleeAI">
                <sequence name="FleeCheck">
                    <condition name="IsLowHP" />
                    <action name="Flee" />
                </sequence>
                <sequence name="CombatSequence">
                    <condition name="PlayerDetected" />
                    <selector name="AttackOrChase">
                        <sequence name="MeleeSequence">
                            <condition name="InMeleeRange" />
                            <action name="MeleeAttack" />
                        </sequence>
                        <action name="Chase" />
                    </selector>
                </sequence>
                <action name="Patrol" />
            </selector>
        )";
        root = parser.parse(xml);
    }

    if (!root) {
        std::cout << "Failed to parse behavior tree.\n";
        return;
    }

    BehaviorTree bt(std::move(root));
    auto& bb = bt.blackboard();

    // Scenario 1: patrol.
    std::cout << "Tick 1 (patrol):\n";
    bb.set("player_visible", false);
    bb.set("hp", 100.0f);
    bt.tick();

    // Scenario 2: chase.
    std::cout << "Tick 2 (chase):\n";
    bb.set("player_visible", true);
    bb.set("distance", 5.0f);
    bt.tick();

    // Scenario 3: attack.
    std::cout << "Tick 3 (melee attack):\n";
    bb.set("distance", 1.0f);
    bt.tick();

    // Scenario 4: flee.
    std::cout << "Tick 4 (flee):\n";
    bb.set("hp", 10.0f);
    bt.tick();
}

int main() {
    run_programmatic_demo();
    run_xml_demo();
    return 0;
}
