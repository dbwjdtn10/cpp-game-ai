#include "fsm/enemy_states.h"
#include "fsm/fsm.h"
#include <cmath>
#include <iostream>

namespace gameai::fsm {

// --- IdleState ---

IdleState::IdleState(EnemyContext& ctx, float idle_duration)
    : State("Idle"), ctx_(ctx), duration_(idle_duration) {}

void IdleState::on_enter() { timer_ = 0.0f; }

void IdleState::on_update(float dt) {
    timer_ += dt;
}

// --- PatrolState ---

PatrolState::PatrolState(EnemyContext& ctx) : State("Patrol"), ctx_(ctx) {}

void PatrolState::on_enter() {}

void PatrolState::on_update(float dt) {
    float tx = ctx_.patrol_forward ? ctx_.patrol_x2 : ctx_.patrol_x1;
    float ty = ctx_.patrol_forward ? ctx_.patrol_y2 : ctx_.patrol_y1;

    move_toward(tx, ty, dt);

    float dx = tx - ctx_.x;
    float dy = ty - ctx_.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 0.5f) {
        ctx_.patrol_forward = !ctx_.patrol_forward;
    }

    // Update facing direction based on movement.
    ctx_.facing_angle = std::atan2(ty - ctx_.y, tx - ctx_.x) * 180.0f / 3.14159265f;
}

void PatrolState::move_toward(float tx, float ty, float dt) {
    float dx = tx - ctx_.x;
    float dy = ty - ctx_.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 0.01f) return;

    float step = ctx_.speed * dt;
    if (step > dist) step = dist;
    ctx_.x += (dx / dist) * step;
    ctx_.y += (dy / dist) * step;
}

// --- ChaseState ---

ChaseState::ChaseState(EnemyContext& ctx) : State("Chase"), ctx_(ctx) {}

void ChaseState::on_update(float dt) {
    float dx = ctx_.player_x - ctx_.x;
    float dy = ctx_.player_y - ctx_.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (dist > 0.01f) {
        float chase_speed = ctx_.speed * 1.5f; // chase is faster
        float step = chase_speed * dt;
        if (step > dist) step = dist;
        ctx_.x += (dx / dist) * step;
        ctx_.y += (dy / dist) * step;
    }

    ctx_.facing_angle = std::atan2(dy, dx) * 180.0f / 3.14159265f;
}

// --- AttackState ---

AttackState::AttackState(EnemyContext& ctx) : State("Attack"), ctx_(ctx) {}

void AttackState::on_enter() {
    ctx_.attack_timer = 0.0f;
}

void AttackState::on_update(float dt) {
    ctx_.attack_timer += dt;
    if (ctx_.attack_timer >= ctx_.attack_cooldown) {
        ctx_.attack_timer = 0.0f;
        // Deal damage (simulated via log).
    }

    // Face the player.
    float dx = ctx_.player_x - ctx_.x;
    float dy = ctx_.player_y - ctx_.y;
    ctx_.facing_angle = std::atan2(dy, dx) * 180.0f / 3.14159265f;
}

// --- FleeState ---

FleeState::FleeState(EnemyContext& ctx) : State("Flee"), ctx_(ctx) {}

void FleeState::on_update(float dt) {
    // Move away from player.
    float dx = ctx_.x - ctx_.player_x;
    float dy = ctx_.y - ctx_.player_y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (dist > 0.01f) {
        float flee_speed = ctx_.speed * 2.0f;
        float step = flee_speed * dt;
        ctx_.x += (dx / dist) * step;
        ctx_.y += (dy / dist) * step;
    }

    ctx_.facing_angle = std::atan2(dy, dx) * 180.0f / 3.14159265f;

    // Slowly recover HP while fleeing.
    ctx_.hp = std::min(ctx_.max_hp, ctx_.hp + 5.0f * dt);
}

// --- DeadState ---

DeadState::DeadState(EnemyContext& ctx) : State("Dead"), ctx_(ctx) {}

void DeadState::on_enter() {}

void DeadState::on_update(float /*dt*/) {
    // Dead enemies do nothing.
}

// --- EnemyFSMBuilder ---

FSM EnemyFSMBuilder::build(EnemyContext& ctx, EnemyType type) {
    FSM fsm;

    // Configure based on enemy type.
    switch (type) {
        case EnemyType::Melee:
            ctx.attack_range = 1.5f;
            ctx.detection_range = 8.0f;
            ctx.speed = 2.0f;
            ctx.flee_hp_threshold = 15.0f;
            ctx.attack_damage = 15.0f;
            ctx.attack_cooldown = 0.8f;
            break;
        case EnemyType::Ranged:
            ctx.attack_range = 8.0f;
            ctx.detection_range = 12.0f;
            ctx.speed = 1.5f;
            ctx.flee_hp_threshold = 30.0f;
            ctx.attack_damage = 8.0f;
            ctx.attack_cooldown = 1.2f;
            break;
        case EnemyType::Boss:
            ctx.max_hp = 300.0f;
            ctx.hp = 300.0f;
            ctx.attack_range = 3.0f;
            ctx.detection_range = 15.0f;
            ctx.speed = 1.0f;
            ctx.flee_hp_threshold = 50.0f;
            ctx.attack_damage = 30.0f;
            ctx.attack_cooldown = 1.5f;
            ctx.fov_angle = 360.0f; // boss has full awareness
            break;
    }

    auto idle = std::make_unique<IdleState>(ctx);
    auto* idle_ptr = dynamic_cast<IdleState*>(idle.get());

    fsm.add_state(std::move(idle));
    fsm.add_state(std::make_unique<PatrolState>(ctx));
    fsm.add_state(std::make_unique<ChaseState>(ctx));
    fsm.add_state(std::make_unique<AttackState>(ctx));
    fsm.add_state(std::make_unique<FleeState>(ctx));
    fsm.add_state(std::make_unique<DeadState>(ctx));

    // Transition: any state -> Dead (highest priority).
    for (const auto& state_name : {"Idle", "Patrol", "Chase", "Attack", "Flee"}) {
        fsm.add_transition(state_name, "Dead",
            [&ctx]() { return ctx.hp <= 0.0f; }, 100);
    }

    // Transition: any combat state -> Flee (when low HP).
    for (const auto& state_name : {"Chase", "Attack"}) {
        fsm.add_transition(state_name, "Flee",
            [&ctx]() { return ctx.hp > 0.0f && ctx.hp <= ctx.flee_hp_threshold; }, 90);
    }

    // Transition: Flee -> Patrol (when HP recovered above threshold).
    fsm.add_transition("Flee", "Patrol",
        [&ctx]() {
            return ctx.hp > ctx.flee_hp_threshold * 2.0f &&
                   ctx.distance_to_player() > ctx.detection_range;
        }, 50);

    // Transition: Idle -> Patrol (after idle timer).
    fsm.add_transition("Idle", "Patrol",
        [idle_ptr]() { return idle_ptr->is_done(); }, 10);

    // Transition: Patrol -> Chase (player detected).
    fsm.add_transition("Patrol", "Chase",
        [&ctx]() { return ctx.player_detected(); }, 50);

    // Transition: Idle -> Chase (player detected).
    fsm.add_transition("Idle", "Chase",
        [&ctx]() { return ctx.player_detected(); }, 50);

    // Transition: Chase -> Attack (in range).
    fsm.add_transition("Chase", "Attack",
        [&ctx]() { return ctx.distance_to_player() <= ctx.attack_range; }, 60);

    // Transition: Attack -> Chase (out of range).
    fsm.add_transition("Attack", "Chase",
        [&ctx]() {
            return ctx.distance_to_player() > ctx.attack_range * 1.2f &&
                   ctx.hp > ctx.flee_hp_threshold;
        }, 40);

    // Transition: Chase -> Patrol (lost sight of player).
    fsm.add_transition("Chase", "Patrol",
        [&ctx]() { return !ctx.player_detected(); }, 30);

    // Transition: Patrol -> Idle (reached patrol point — cycle back to idle).
    // This keeps the patrol-idle loop going.

    return fsm;
}

} // namespace gameai::fsm
