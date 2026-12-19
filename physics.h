#ifndef RELATIVITY
#define RELATIVITY
#include <cmath>
#include <iostream>
#include "config.h"

inline double getLF(const vec3 &v) {
    return 1.0f / std::sqrt(1 - v.mag2() / C2);
}

inline double betaLF(const vec3 &B) {
    return 1.0f / std::sqrt(1 - B.mag2());
}

inline vec3 betaRel(const vec3 &B_ref, const vec3 &B_obj) {
    const double LF_ref = betaLF(B_ref);
    return (B_obj * (1.0f / LF_ref) - B_ref + B_ref * (LF_ref / (LF_ref + 1) * (B_ref * B_obj))) * (
               1.0f / (1 - B_ref * B_obj));
}

struct FrameState {
    vec3 vel;
    vec3 pos;

    FrameState() : vel(INVALID_VEC3), pos(INVALID_VEC3) {
    }

    FrameState(const vec3 &vel, const vec3 &pos) : vel(vel), pos(pos) {
    }
};

const FrameState INVALID_FRAME;

template<typename T, int len>
class CircularStack {
    T *arr;
    int head;

public:
    explicit CircularStack() : arr(new T[len]{}), head(len - 1) {
    }

    void append(const T &val) {
        head = (head + 1) % len;
        arr[head] = val;
    }

    T &operator[](const int idx) {
        int r_idx = head + idx;
        if (r_idx < 0) r_idx += len;
        return arr[r_idx];
    }

    const T &operator[](const int idx) const {
        int r_idx = head + idx;
        if (r_idx < 0) r_idx += len;
        return arr[r_idx];
    }

    void setAll(const T &val) {
        for (int i = 0; i < len; i++) arr[i] = val;
    }

    ~CircularStack() {
        delete[] arr;
    }
};


/* Reference frame of a rigid body's CoM. */
struct CMRefFrame {
    vec3 pos;
    vec3 vel;
    vec3 p;
    double mass = 1.0;
    double theta = 0.0;
    double phi = 0.0;
    double angular_vel = 0.0;
    double angular_acc = 0.0;

    CMRefFrame() = default;

    CMRefFrame(const vec3 &pos, const vec3 &vel) : pos(pos) {
        if (vel.mag() > C) std::cerr << "VELOCITY GREATER THAN C!\n";
        setVelocity(vel);
    }

    virtual ~CMRefFrame() = default;

    void process1(const double dt) {
        /**
         * @brief First half of Verlet integration.
         * Run BEFORE all applyForce and applyImpulse operations for the current physics frame.
         */
        p_buffer = p + force * 0.5 * dt;
        vel = p_buffer * (1.0 / std::sqrt(mass + p_buffer.mag2() / C2));
        pos += vel * dt;
    }

    void process2(const double dt) {
        /**
         * @brief Second half of Verlet integration.
         * Run AFTER all applyForce and applyImpulse operations for the current physics frame.
         */
        p = p_buffer + force * 0.5 * dt;
        force = {0.0, 0.0, 0.0};
    }

    void setVelocity(const vec3 &new_vel) {
        if (new_vel.mag() > C) std::cerr << std::format("OBJECT VELOCITY {:2f} C> 1.0C\n", new_vel.mag() / C);
        p = new_vel * getLF(new_vel);
    }

    void applyForce(const vec3 &app_force, const vec3 &app_pos) {
        // TODO: Force application translation + rotation. Directly affects force.
    }

    void applyImpulse(const vec3 &impulse, const vec3 &app_pos) {
        // TODO: Impulse application translation + rotation. Directly affects p_buffer.
    }

private:
    vec3 force, acc, p_buffer;
};

struct KeyPress {
    bool W = false, A = false, S = false, D = false;
};

struct CamRefFrame {
    vec3 force, vel, pos, p;
    double theta = 0.0, phi = 0.0;

    CamRefFrame() = default;

    CamRefFrame(const vec3 &pos) : pos(pos) {
    }

    void process(const double dt) {
        p += force * dt;
        vel = p * (1.0 / std::sqrt(cam_mass * cam_mass + p.mag2() / C2));
        pos += vel * dt * getLF(vel); // "Length contraction" along motion
    }

    void consumeKeys(const KeyPress &keyPress) {
        const vec3 forward{
            std::sin(theta) * std::cos(phi),
            std::sin(phi),
            std::cos(theta) * std::cos(phi)
        };
        const vec3 right{std::cos(theta), 0.0, -std::sin(theta)};

        force = {0.0, 0.0, 0.0};
        if (keyPress.W) force += forward * cam_movement_force;
        if (keyPress.S) force -= forward * cam_movement_force;
        if (keyPress.D) force += right * cam_movement_force;
        if (keyPress.A) force -= right * cam_movement_force;
        if (const double mag = force.mag(); mag > cam_movement_force)
            force *= cam_movement_force / mag;
        force -= p * cam_movement_friction;
    }

    void setVelocity(const vec3 &new_vel) {
        if (new_vel.mag() > C) std::cerr << std::format("OBJECT VELOCITY {:2f}C> 1.00C\n", new_vel.mag() / C);
        p = new_vel * getLF(new_vel) * cam_mass;
    }
};

class BaseObj;

struct VtxRefFrame {
    vec3 pos;
    vec3 vel;
    unsigned optical_idx = -1;
    const BaseObj *owner = nullptr;

    void saveState() {
        history.append({vel, pos});
    }

    [[nodiscard]] double tRet(const CamRefFrame &cam) const {
        // For accurate tRet, go through the circular array until (cam.pos - frame.pos)/c - t_ret*fps ~= 0
        const vec3 dx = cam.pos - pos;
        const vec3 v_rel = cam.vel - vel;

        const double a = v_rel.mag2() - C2;
        const double b = 2.0f * (dx * v_rel);
        const double c = dx.mag2();
        const double discriminant = b * b - 4.0f * a * c;
        const double sqrt_disc = std::sqrt(discriminant);

        const double t1 = (-b + sqrt_disc) / (2.0f * a);
        const double t2 = (-b - sqrt_disc) / (2.0f * a);
        const double t_ret = t1 < 0.0f ? t1 : t2;

        return t_ret;
    }

    Array<float, 3> getOptPos(const CamRefFrame &cam, const double t_ret) {
        const vec3 x_emit = getState(t_ret).pos;
        if (x_emit == INVALID_VEC3) return INVALID_FLOAT_ARR3;

        // Lorentz boost the emission event into the camera rest frame
        const vec3 x_rel = x_emit - cam.pos;
        const vec3 V = cam.vel;
        const double V2 = V.mag2();

        vec3 x_new;
        if (V2 > 1e-12) {
            const double LF_cam = getLF(cam.vel);
            const double v_dot_x = V * x_rel;
            const double scale = (LF_cam - 1.0f) * v_dot_x / V2 - LF_cam * t_ret;
            x_new = x_rel + V * scale;
        } else {
            x_new = x_rel;
        }

        return {
            static_cast<float>(x_new[0]),
            static_cast<float>(x_new[1]),
            static_cast<float>(x_new[2])
        };
    }

    FrameState getState(const double t_ret) {
        const int lower_t = std::floor(t_ret * fps);
        const int upper_t = std::ceil(t_ret * fps);

        if (lower_t < -MAX_PAST_TIME * fps) return INVALID_FRAME; // Outside view distance
        const vec3 state_pos = history[lower_t].pos.lerp(history[upper_t].pos, 0.5);
        const vec3 state_vel = history[lower_t].vel.lerp(history[upper_t].vel, 0.5);
        return {state_vel, state_pos};
    }

    void resetHistory() {
        history.setAll({vel, pos});
    }

private:
    CircularStack<FrameState, MAX_PAST_TIME * fps> history; // Visual state at history[fps * t_ret]
};


#endif
