#pragma once

#include "state.h"
#include <cmath>
#include <string>
#include <iostream>

namespace gameai::fsm {

// Shared context for enemy AI.
struct EnemyContext {
    // Position.
    float x = 0.0f, y = 0.0f;

    // Player position.
    float player_x = 0.0f, player_y = 0.0f;

    // Stats.
    float hp = 100.0f;
    float max_hp = 100.0f;
    float speed = 2.0f;
    float attack_range = 1.5f;
    float detection_range = 10.0f;
    float flee_hp_threshold = 20.0f;
    float fov_angle = 120.0f; // degrees
    float facing_angle = 0.0f; // degrees, 0 = right

    // Patrol.
    float patrol_x1 = -5.0f, patrol_y1 = 0.0f;
    float patrol_x2 = 5.0f, patrol_y2 = 0.0f;
    bool patrol_forward = true;

    // Attack.
    float attack_damage = 10.0f;
    float attack_cooldown = 1.0f;
    float attack_timer = 0.0f;

    // Computed helpers.
    float distance_to_player() const {
        float dx = player_x - x;
        float dy = player_y - y;
        return std::sqrt(dx * dx + dy * dy);
    }

    float angle_to_player() const {
        return std::atan2(player_y - y, player_x - x) * 180.0f / 3.14159265f;
    }

    bool player_in_fov() const {
        float angle = angle_to_player();
        float diff = angle - facing_angle;
        // Normalize to [-180, 180].
        while (diff > 180.0f) diff -= 360.0f;
        while (diff < -180.0f) diff += 360.0f;
        return std::abs(diff) <= fov_angle / 2.0f;
    }

    bool player_detected() const {
        return distance_to_player() <= detection_range && player_in_fov();
    }
};

// --- Concrete states ---

class IdleState : public State {
public:
    IdleState(EnemyContext& ctx, float idle_duration = 2.0f);
    void on_enter() override;
    void on_update(float dt) override;
    bool is_done() const { return timer_ >= duration_; }

private:
    EnemyContext& ctx_;
    float duration_;
    float timer_ = 0.0f;
};

class PatrolState : public State {
public:
    explicit PatrolState(EnemyContext& ctx);
    void on_enter() override;
    void on_update(float dt) override;

private:
    EnemyContext& ctx_;
    void move_toward(float tx, float ty, float dt);
};

class ChaseState : public State {
public:
    explicit ChaseState(EnemyContext& ctx);
    void on_update(float dt) override;

private:
    EnemyContext& ctx_;
};

class AttackState : public State {
public:
    explicit AttackState(EnemyContext& ctx);
    void on_enter() override;
    void on_update(float dt) override;

private:
    EnemyContext& ctx_;
};

class FleeState : public State {
public:
    explicit FleeState(EnemyContext& ctx);
    void on_update(float dt) override;

private:
    EnemyContext& ctx_;
};

class DeadState : public State {
public:
    explicit DeadState(EnemyContext& ctx);
    void on_enter() override;
    void on_update(float dt) override;

private:
    EnemyContext& ctx_;
};

// Factory: builds a complete enemy FSM with all states and transitions.
struct EnemyFSMBuilder {
    // Enemy types.
    enum class EnemyType { Melee, Ranged, Boss };

    static FSM build(EnemyContext& ctx, EnemyType type = EnemyType::Melee);
};

} // namespace gameai::fsm
