#include <iostream>
#include <chrono>
#include <thread>

#include "debug_tools.h"
#include "vector_matrix.h"
#include "objects.h"
#include "collision.h"
#include "physics.h"
#include "config.h"
using Clock = std::chrono::steady_clock;


int main() {
    GlobalVertices global_dat;
    CamRefFrame cam(vec3{0.0, 0.0, 0.0});
    BaseObj test_obj{
        {
            vec3{0.0, 0.0, 0.0},
            vec3{-10.0, -10.0, 0.0},
            vec3{10.0, -10.0, 0.0}
        },
        global_dat.allocVtc(3, tris({0u, 1u, 2u})),
        global_dat.allocJoints(tris({0u, 1u, 2u})),
        global_dat.allocCollTris(tris({0u, 1u, 2u})),
        global_dat
    };
    test_obj.offset({0.0, 0.0, 100.0}, global_dat);

    double total_t = 0.0;
    int total_physics_frames = 0;
    auto cur_time = Clock::now();

    const auto start_time = cur_time;
    while (total_t < 2.0 * speedup) {
        cam.consumeKeys({.W = true, .A = false, .S = false, .D = false}); // FOR TESTING ONLY

        auto new_time = Clock::now();
        double dt = std::chrono::duration<double>(new_time - cur_time).count();
        if (dt < min_dt) continue;

        cur_time = new_time;
        time_since_last_frame += dt;

        if (time_since_last_frame >= spf) {
            time_since_last_frame = 0.0;
            // Render OpenGL frame
        }

        dt *= speedup;
        cam.process(dt);
        test_obj.process1(dt, cam, global_dat);

        // TODO: Object physics & collisions here. Accumulate results using obj.applyForce & obj.applyImpulse.

        test_obj.process2(dt);
        total_t += dt;
        total_physics_frames++;
    }
    const auto end_time = Clock::now();

    test_obj.printDat(global_dat);
    std::cout << "Cam pos (world): " << cam.pos << '\n';
    std::cout << "Cam vel (world): " << cam.vel << '\n';
    std::cout << "Total time: " << total_t << "s\n";
    std::cout << "Actual time: " << std::chrono::duration<double>(end_time - start_time) << '\n';
    std::cout << "Average PPS: " << static_cast<double>(total_physics_frames) / total_t << '\n'; // Physics Per Second

    return 0;
}
