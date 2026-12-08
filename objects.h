#ifndef OBJECTS
#define OBJECTS
#include "vector_matrix.h"
#include "physics.h"

struct GlobalVertices {
    std::vector<Array<float, 3> > optical_vtc; // double instead of double for GPU rendering
    tris triangle_opt; // Optical tris

    std::vector<VtxRefFrame> world_vtc;
    tris triangle_coll; // Collision tris
    tris triangle_joints; // Soft bodies

    Range allocVtc(const unsigned n, tris &&opt_tris) {
        /**
         * @brief Allocates world & optical vertices to their global arrays.
         * Not all world vertices may be visible (e.g. supports inside a soft body). This is why they are allocated
         * separately and then mapped.
         *
         * @todo Research how OS kernels handle internal fragmentation and apply it here.
         */

        const Range alloc_world_vtc = {world_vtc.size(), world_vtc.size() + n};
        const Range alloc_opt_vtc = {optical_vtc.size(), optical_vtc.size() + opt_tris.size() * 3};

        old_world_vtx_size = world_vtc.size();
        world_vtc.resize(world_vtc.size() + n);
        optical_vtc.resize(optical_vtc.size() + opt_tris.size() * 3);

        allocTris(triangle_opt, std::move(opt_tris));

        for (unsigned v_w = alloc_world_vtc.first, v_o = alloc_opt_vtc.first; v_o < alloc_opt_vtc.last; v_w++, v_o++)
            world_vtc[v_w].optical_idx = v_o;

        return alloc_world_vtc;
    }

    Range allocJoints(tris &&new_tris) {
        return allocTris(triangle_joints, std::move(new_tris));
    }

    Range allocCollTris(tris &&new_tris) {
        return allocTris(triangle_coll, std::move(new_tris));
    }

    Range allocOptTris(tris &&new_tris) {
        return allocTris(triangle_opt, std::move(new_tris));
    }

private:
    unsigned old_world_vtx_size = 0;

    Range allocTris(tris &tri_owner, tris &&tris_to_append) const {
        /**
         * @brief Extends tri_owner with tris_to_append.
         * allocVtc must be called before this.
         */

        for (auto &tri: tris_to_append)
            for (unsigned &vtx: tri)
                vtx += old_world_vtx_size;

        const Range alloc_tris = {tri_owner.size(), tri_owner.size() + tris_to_append.size()};
        tri_owner.reserve(tri_owner.size() + tris_to_append.size());
        tri_owner.append_range(std::views::as_rvalue(tris_to_append));
        return alloc_tris;
    }
};

struct ObjVtxDat {
    const std::vector<vec3> static_vtc;
    Range alloc_vtc;
    Range alloc_joints;
    Range alloc_coll;

    explicit ObjVtxDat(std::vector<vec3> &&vertices,
                       const Range &alloc_vtc,
                       const Range &alloc_joints,
                       const Range &alloc_coll)
        : static_vtc(vertices), alloc_vtc(alloc_vtc), alloc_joints(alloc_joints), alloc_coll(alloc_coll) {
    }
};

class BaseObj {
protected:
    CMRefFrame center;
    ObjVtxDat vtx_dat;

    void updateWorldVtc(GlobalVertices &global_dat) const {
        /* Update world vertices based on CoM attributes */
        for (const auto v: vtx_dat.alloc_vtc)
            global_dat.world_vtc[v].pos = center.pos + vtx_dat.static_vtc[v];

        // TODO: Apply rotations to world vertices from initial positions based on center.theta & center.phi
    }

public:
    explicit BaseObj(std::vector<vec3> &&static_vertices,
                     const Range &alloc_vtc,
                     const Range &alloc_joints,
                     const Range &alloc_coll_tris,
                     GlobalVertices &global_dat)
        : vtx_dat(std::move(static_vertices), alloc_vtc, alloc_joints, alloc_coll_tris) {
        for (const auto v: alloc_vtc)
            global_dat.world_vtc[v].owner = this;
    }

    virtual ~BaseObj() = default;

    void printDat(const GlobalVertices &global_dat) const {
        std::cout << "Vertices (world):\n";
        for (const auto v: vtx_dat.alloc_vtc)
            std::cout << global_dat.world_vtc[v].pos << '\n';

        std::cout << "Vertices (optical):\n";
        for (const auto v: vtx_dat.alloc_vtc)
            if (const unsigned opt_idx = global_dat.world_vtc[v].optical_idx; opt_idx != -1)
                std::cout << global_dat.optical_vtc[opt_idx] << '\n';

        std::cout << '\n';
    }

    void process1(const double dt, const CamRefFrame &cam, GlobalVertices &global_dat) {
        center.process1(dt);
        updateWorldVtc(global_dat);

        if (time_since_last_frame != 0.0) return;
        for (const auto v: vtx_dat.alloc_vtc) {
            VtxRefFrame &world_vtx = global_dat.world_vtc[v];
            world_vtx.saveState();

            if (world_vtx.optical_idx == -1) continue;
            const double t_ret = world_vtx.tRet(cam);
            global_dat.optical_vtc[world_vtx.optical_idx] = world_vtx.getOptPos(cam, t_ret);
        }
    }

    void process2(const double dt) {
        center.process2(dt);
    }

    void offset(const vec3 &dx, GlobalVertices &global_dat) {
        center.pos += dx;
        updateWorldVtc(global_dat);
        resetHistory(global_dat);
    }

    void resetHistory(GlobalVertices &global_dat) const {
        for (const auto v: vtx_dat.alloc_vtc)
            global_dat.world_vtc[v].resetHistory();
    }
};

#endif
