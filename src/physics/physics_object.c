#include "physics_object.h"

#include <cvector_utils.h>

#include "../structure/cvector.h"
#include "../math/math_utils.h"
#include "../math/vector.h"
#include "../util/interface99_extensions.h"
#include "../game/blocks/blocks.h"
#include "../logging/logging.h"
#include "aabb.h"
#include "psxgte.h"

// Forward declaration
IBlock* worldGetBlock(const World* world, const VECTOR* position);

void iPhysicsObjectInit(PhysicsObject* physics_object,
                        const PhysicsObjectConfig* config,
                        const PhysicsObjectUpdateHandlers* update_handlers) {
    if (config == NULL) {
        errorAbort("[ERROR] Physics object must have a config supplied\n");
        return;
    } else if (update_handlers == NULL) {
        errorAbort("[ERROR] Physics object must have update handlers supplied\n");
        return;
    }
    physics_object->rotation.pitch = 0;
    physics_object->rotation.yaw = 0;
    physics_object->velocity = vec3_i32(0);
    physics_object->move.forward = 0;
    physics_object->move.strafe = 0;
    physics_object->fall_distance = 0;
    physics_object->aabb = (AABB) {0};
    physics_object->flags = (PhysicsObjectFlags) {0};
    physics_object->flags.on_ground = true;
    physics_object->config = config;
    physics_object->update_handlers = update_handlers;
    physics_object->y_size = 0;
    iPhysicsObjectSetPosition(physics_object, NULL);
}

void iPhysicsObjectSetPosition(PhysicsObject* physics_object, const VECTOR* position) {
    physics_object->position = position == NULL ? vec3_i32(0) : *position;
    physics_object->aabb = (AABB) {
        .min = vec3_i32(
            physics_object->position.vx - physics_object->config->radius,
            physics_object->position.vy + physics_object->config->y_offset,
            physics_object->position.vz - physics_object->config->radius
        ),
        .max = vec3_i32(
            physics_object->position.vx + physics_object->config->radius,
            physics_object->position.vy + physics_object->config->y_offset + physics_object->config->height,
            physics_object->position.vz + physics_object->config->radius
        ),
    };
}

/* Order:
 * update(...) { ... moveWithHeading(...) ... }
 * moveWithHeading(...) { ... move(...) ... }
 * move(...) { ... }
 */

void iPhysicsObjectUpdate(VSelf, World* world, void* ctx) ALIAS("IPhysicsObject_update");
void IPhysicsObject_update(VSelf, World* world, void* ctx) {
    VSELF(PhysicsObject);
    const PhysicsObjectFlags* flags = &self->flags;
    if (flags->jumping) {
        if (flags->in_water || flags->in_lava) {
            self->velocity.vy += 2867; // ONE_BLOCK * 0.04 = 2867
        } else if (flags->on_ground) {
            self->velocity.vy += self->config->jump_height;
        }
    }
    self->move.strafe = fixedMul(self->move.strafe, 4014); // ONE * 0.98 = 4014
    self->move.forward = fixedMul(self->move.forward, 4014); // ONE * 0.98 = 4014
    iPhysicsObjectMoveWithHeading(
        self,
        world,
        self->move.strafe,
        self->move.forward,
        ctx
    );
}

i32 resolveGroundAcceleration(const PhysicsObject* physics_object,
                              const World* world,
                              fixedi32 scaling) {
    if (!physics_object->flags.on_ground) {
        return scaling;
    }
    // scaling = 156549; // ONE_BLOCK * 546.0 * 0.1 * 0.1 * 0.1
    scaling = 2236; // ONE * 546.0 * 0.1 * 0.1 * 0.1
    VECTOR position = vec3_i32(
        fixedFloor(physics_object->position.vx, ONE_BLOCK) / ONE_BLOCK,
        fixedFloor(physics_object->aabb.min.vy, ONE_BLOCK) / ONE_BLOCK,
        fixedFloor(physics_object->position.vz, ONE_BLOCK) / ONE_BLOCK
    );
    position.vy--;
    const IBlock* iblock = worldGetBlock(world, &position);
    if (iblock == NULL) {
        return scaling;
    }
    const Block* block = VCAST_PTR(Block*, iblock);
    if (blockGetType(block->id) != BLOCK_TYPE_EMPTY) {
        scaling = block_attributes[block->id].slipperiness;
    }
    return scaling;
}

void iPhysicsObjectMoveWithHeading(VSelf,
                                   World* world,
                                   fixedi32 move_strafe,
                                   fixedi32 move_forward,
                                   void* ctx) ALIAS("IPhysicsObject_moveWithHeading");
void IPhysicsObject_moveWithHeading(VSelf,
                                    World* world,
                                    fixedi32 move_strafe,
                                    fixedi32 move_forward,
                                    void* ctx) {
    VSELF(PhysicsObject);
    // ONE * 0.91 = 3727
    // ONE * 0.16277136 = 666
    // ONE * 0.1 = 409
    // ONE * 0.02 = 81
    // 0.16277136 / (0.1 * 0.1 * 0.1) = 162.77136
    // ((666 << 12) / ((((409 * 409) >> 12) * 409) >> 12)) / (1 << 12) = 222 (inaccuracy here)

    // This determines the amount of movement applied at this tick
    // essentially implying movement speed
    fixedi32 scaling = resolveGroundAcceleration(
        self,
        world,
        3727 // ONE * 0.91
    );
    // Doesn't update position, only modifies velocity
    iPhysicsObjectMoveFlying(
        self,
        move_strafe,
        move_forward,
        scaling
    );
    // This determines sliding effect on blocks (e.g. ice vs grass),
    // or how much x/z velocity will be preserved into the next tick
    scaling = resolveGroundAcceleration(
        self,
        world,
        2457 // ONE * 0.6
    );
    VECTOR* velocity = &self->velocity;
    iPhysicsObjectMove(
        self,
        world,
        velocity->vx,
        velocity->vy,
        velocity->vz,
        ctx
    );
    if (!self->flags.no_clip && !self->flags.on_ground) {
        velocity->vy -= self->config->gravity;
        velocity->vy = fixedMul(velocity->vy, 4014); // ONE * 0.98 = 4014
    }
    velocity->vx = absMinBound(fixedMul(velocity->vx, scaling), MINIMUM_VELOCITY, 0);
    velocity->vz = absMinBound(fixedMul(velocity->vz, scaling), MINIMUM_VELOCITY, 0);
}

typedef void (*BlockInteractionTester)(const Block* block,
                                       const VECTOR position, // [0, ONE_BLOCK)
                                       const AABB* player_aabb,
                                       cvector(AABB)* out_aabbs);

static void solidBlockInteractionTester(UNUSED const Block* block,
                                       const VECTOR position,
                                       const AABB* player_aabb,
                                       cvector(AABB)* out_aabbs) {
    const AABB block_aabb = (AABB) {
        .min = position,
        .max = vec3_const_add(position, ONE_BLOCK)
    };
    // DEBUG_LOG(
    //     "(block interaction)"
    //     "player: " VEC_PATTERN " "
    //     "min: " VEC_PATTERN " "
    //     "max: " VEC_PATTERN "\n",
    //     VEC_LAYOUT(position),
    //     VEC_LAYOUT(block_aabb.min),
    //     VEC_LAYOUT(block_aabb.max)
    // );
    if (aabbIntersects(player_aabb, &block_aabb)) {
        cvector_push_back_safe(out_aabbs, block_aabb);
    }
}

static const AABB STAIR_TOP_AABB[FACE_DIRECTION_COUNT] = {
    [FACE_DIR_DOWN]=(AABB) {0},
    [FACE_DIR_UP]=(AABB) {0},
    [FACE_DIR_LEFT]={
        .min = vec3_i32(
            ONE_BLOCK >> 1,
            ONE_BLOCK >> 1,
            0
        ),
        .max = vec3_i32(
            ONE_BLOCK,
            ONE_BLOCK,
            ONE_BLOCK
        )
    },
    [FACE_DIR_RIGHT]={
        .min = vec3_i32(
            0,
            ONE_BLOCK >> 1,
            0
        ),
        .max = vec3_i32(
            ONE_BLOCK >> 1,
            ONE_BLOCK >> 1,
            ONE_BLOCK
        )
    },
    [FACE_DIR_BACK]={
        .min = vec3_i32(
            0,
            ONE_BLOCK >> 1,
            ONE_BLOCK >> 1
        ),
        .max = vec3_i32(
            ONE_BLOCK,
            ONE_BLOCK,
            ONE_BLOCK
        )
    },
    [FACE_DIR_FRONT]={
        .min = vec3_i32(
            0,
            ONE_BLOCK >> 1,
            0
        ),
        .max = vec3_i32(
            ONE_BLOCK,
            ONE_BLOCK >> 1,
            ONE_BLOCK >> 1
        )
    }
};

static void stairBlockInteractionTester(const Block* block,
                                        const VECTOR position,
                                        const AABB* player_aabb,
                                        cvector(AABB)* out_aabbs) {
    AABB top_aabb = STAIR_TOP_AABB[block->orientation];
    top_aabb.min = vec3_add(top_aabb.min, position);
    top_aabb.max = vec3_add(top_aabb.max, position);
    if (aabbIntersects(player_aabb, &top_aabb)) {
        cvector_push_back_safe(out_aabbs, top_aabb);
    }
    const AABB bottom_aabb = (AABB) {
        .min = position,
        .max = vec3_i32(
            position.vx + ONE_BLOCK,
            position.vy + (ONE_BLOCK >> 1),
            position.vz + ONE_BLOCK
        )
    };
    if (aabbIntersects(player_aabb, &bottom_aabb)) {
        cvector_push_back_safe(out_aabbs, bottom_aabb);
    }
}

static const BlockInteractionTester BLOCK_TYPE_INTERACTION_TESTERS[BLOCK_TYPE_COUNT] = {
    [BLOCK_TYPE_EMPTY]=NULL,
    [BLOCK_TYPE_SOLID]=solidBlockInteractionTester,
    [BLOCK_TYPE_STAIR]=stairBlockInteractionTester,
    // TODO: Implement the rest of these
    [BLOCK_TYPE_SLAB]=NULL,
    [BLOCK_TYPE_FENCE]=NULL,
    [BLOCK_TYPE_CROSS]=NULL,
    [BLOCK_TYPE_HASH]=NULL,
    [BLOCK_TYPE_PLATE]=NULL,
    [BLOCK_TYPE_DOOR]=NULL,
    [BLOCK_TYPE_TRAP_DOOR]=NULL,
    [BLOCK_TYPE_ROD]=NULL,
    [BLOCK_TYPE_LIQUID]=NULL,
};

static cvector(AABB) getCollidingAABBs(const World* world, const AABB* aabb) {
    cvector(AABB) collided_aabbs = NULL;
    cvector_init(collided_aabbs, 0, NULL);
    const i32 min_x = fixedFloor(aabb->min.vx, ONE_BLOCK) / ONE_BLOCK;
    const i32 max_x = fixedFloor(aabb->max.vx + ONE_BLOCK, ONE_BLOCK) / ONE_BLOCK;
    // DEBUG_LOG("X min: %d max: %d\n", min_x, max_x);
    const i32 min_y = fixedFloor(aabb->min.vy, ONE_BLOCK) / ONE_BLOCK;
    const i32 max_y = fixedFloor(aabb->max.vy + ONE_BLOCK, ONE_BLOCK) / ONE_BLOCK;
    // DEBUG_LOG("Y min: %d max: %d\n", min_y, max_y);
    const i32 min_z = fixedFloor(aabb->min.vz, ONE_BLOCK) / ONE_BLOCK;
    const i32 max_z = fixedFloor(aabb->max.vz + ONE_BLOCK, ONE_BLOCK) / ONE_BLOCK;
    // DEBUG_LOG("Z min: %d max: %d\n", min_z, max_z);
    // NOTE: We could use the PhysicsObjectConfig::collision_intervals struct entries
    //       to allow for customisation of the detection points here instead of per-block
    //       indices. I don't think it will really help though since the AABB is already
    //       defined in terms of PhysicsObjectConfig::width & PhysicsObjectConfig::height
    for (i32 x = min_x; x < max_x; x++) {
        for (i32 z = min_z; z < max_z; z++) {
            for (i32 y = min_y - 1; y < max_y; y++) {
                const VECTOR position = vec3_i32(x, y, z);
                // DEBUG_LOG("pos " VEC_PATTERN "\n", VEC_LAYOUT(position));
                const IBlock* iblock = worldGetBlock(world, &position);
                if (iblock == NULL) {
                    continue;
                }
                const Block* block = VCAST_PTR(const Block*, iblock);
                const BlockInteractionTester tester = BLOCK_TYPE_INTERACTION_TESTERS[blockGetType(block->id)];
                if (tester == NULL) continue;
                tester(
                    block,
                    vec3_const_mul(position, ONE_BLOCK),
                    aabb,
                    &collided_aabbs
                );
            }
        }
    }
    return collided_aabbs;
}

void updateFallState(PhysicsObject* physics_object, const i32 velocity_y, void* ctx) {
    if (physics_object->flags.on_ground) {
        if (physics_object->fall_distance > 0) {
            const PhysicsObjectFall fall_handler = physics_object->update_handlers->fall_handler;
            if (fall_handler != NULL) {
                fall_handler(physics_object, physics_object->fall_distance, ctx);
            }
            physics_object->fall_distance = 0;
        }
    } else {
        physics_object->fall_distance -= velocity_y;
    }
}

void collideWithWorld(PhysicsObject* physics_object,
                      const World* world,
                      fixedi32 vel_x,
                      fixedi32 vel_y,
                      fixedi32 vel_z,
                      void* ctx) {
    const AABB original_aabb = physics_object->aabb;
    const fixedi32 curr_vel_x = vel_x;
    const fixedi32 curr_vel_y = vel_y;
    const fixedi32 curr_vel_z = vel_z;
    // DEBUG_LOG("Curr vel " VEC_PATTERN "\n", vel_x, vel_y, vel_z);
    AABB aabb = (AABB) {0};
    // DEBUG_LOG("Physics AABB min: " VEC_PATTERN " max: " VEC_PATTERN "\n", VEC_LAYOUT(physics_object->aabb.min), VEC_LAYOUT(physics_object->aabb.max));
    aabbAddCoord(&physics_object->aabb, &aabb, vel_x, vel_y, vel_z);
    // DEBUG_LOG("Physics AABB (other) min: " VEC_PATTERN " max: " VEC_PATTERN "\n", VEC_LAYOUT(aabb.min), VEC_LAYOUT(aabb.max));
    cvector(AABB) collided_aabbs = getCollidingAABBs(world, &aabb);
    AABB const* elem = NULL;
    bool aabb_collides_steppable = false;
    // Determine closest y value or default to current value
    cvector_for_each_in(elem, collided_aabbs) {
        const fixedi32 y_diff = elem->max.vy - original_aabb.min.vy;
        if (y_diff > 0 && y_diff <= (fixedi32) physics_object->config->step_height) {
            DEBUG_LOG(
                "Max: %d Min: %d Diff: %d Step height: %d\n",
                elem->max.vy,
                physics_object->aabb.min.vy,
                y_diff,
                physics_object->config->step_height
            );
            aabb_collides_steppable = true;
        }
        vel_y = aabbYOffset(elem, &physics_object->aabb, vel_y);
    }
    aabbOffset(&physics_object->aabb, 0, vel_y, 0);
    // Determine closest x value or default to current value
    cvector_for_each_in(elem, collided_aabbs) {
        vel_x = aabbXOffset(elem, &physics_object->aabb, vel_x);
    }
    aabbOffset(&physics_object->aabb, vel_x, 0, 0);
    // Determine closest z value or default to current value
    cvector_for_each_in(elem, collided_aabbs) {
        vel_z = aabbZOffset(elem, &physics_object->aabb, vel_z);
    }
    aabbOffset(&physics_object->aabb, 0, 0, vel_z);
    const bool moving_up_or_on_ground = physics_object->flags.on_ground
                                        || physics_object->flags.crouching
                                        || (curr_vel_y != vel_y && curr_vel_y < 0);
    const bool moving_horizontally = curr_vel_x != vel_x || curr_vel_z != vel_z;
    if (physics_object->config->step_height > 0
        && aabb_collides_steppable
        && moving_up_or_on_ground
        && moving_horizontally) {
        const fixedi32 step_vel_x = vel_x;
        const fixedi32 step_vel_y = vel_y;
        const fixedi32 step_vel_z = vel_z;
        vel_x = curr_vel_x;
        vel_y = physics_object->config->step_height;
        vel_z = curr_vel_z;
        AABB step_aabb = (AABB) {0};
        aabbAddCoord(&original_aabb, &step_aabb, curr_vel_x, vel_y, curr_vel_z);
        physics_object->aabb = original_aabb;
        cvector_free(collided_aabbs);
        collided_aabbs = getCollidingAABBs(world, &step_aabb);
        // Determine closest y value or default to current value
        cvector_for_each_in(elem, collided_aabbs) {
            vel_y = aabbYOffset(elem, &physics_object->aabb, vel_y);
        }
        aabbOffset(&physics_object->aabb, 0, vel_y, 0);
        // Determine closest x value or default to current value
        cvector_for_each_in(elem, collided_aabbs) {
            vel_x = aabbXOffset(elem, &physics_object->aabb, vel_x);
        }
        aabbOffset(&physics_object->aabb, vel_x, 0, 0);
        // Determine closest z value or default to current value
        cvector_for_each_in(elem, collided_aabbs) {
            vel_z = aabbZOffset(elem, &physics_object->aabb, vel_z);
        }
        aabbOffset(&physics_object->aabb, 0, 0, vel_z);
        vel_y -= physics_object->config->step_height;
        cvector_for_each_in(elem, collided_aabbs) {
            vel_y = aabbYOffset(elem, &physics_object->aabb, vel_y);
        }
        aabbOffset(&physics_object->aabb, 0, vel_y, 0);
        if(step_vel_x * step_vel_x + step_vel_z * step_vel_z >= vel_x * vel_x + vel_z * vel_z) {
            vel_x = step_vel_x;
            vel_y = step_vel_y;
            vel_z = step_vel_z;
            physics_object->aabb = step_aabb;
        }
        // else {
        //     const fixedi32 y_fractional = physics_object->aabb.min.vy & (ONE - 1);
        //     if(y_fractional > 0) {
        //         physics_object->y_size += y_fractional + 41; // 0.01 * ONE = 40.96 ~> 41
        //     }
        // }
    }
    // Make the new position at the bottom centre of the AABB
    physics_object->position.vx = (physics_object->aabb.min.vx + physics_object->aabb.max.vx) >> 1;
    physics_object->position.vy = physics_object->aabb.min.vy
                                + physics_object->config->y_offset
                                - physics_object->y_size;
    physics_object->position.vz = (physics_object->aabb.min.vz + physics_object->aabb.max.vz) >> 1;
    physics_object->flags.collided_horizontal = curr_vel_x != vel_x || curr_vel_z != vel_z;
    physics_object->flags.collided_vertical = curr_vel_y != vel_y;
    physics_object->flags.on_ground = curr_vel_y != vel_y && curr_vel_y < 0;
    physics_object->flags.collided = physics_object->flags.collided_horizontal
                                    || physics_object->flags.collided_vertical;
    updateFallState(physics_object, vel_y, ctx);
    if (curr_vel_x != vel_x) {
        physics_object->velocity.vx = 0;
    }
    if (curr_vel_y != vel_y) {
        physics_object->velocity.vy = 0;
    }
    if (curr_vel_z != vel_z) {
        physics_object->velocity.vz = 0;
    }
    if (collided_aabbs != NULL) {
        cvector_free(collided_aabbs);
    }
}

void iPhysicsObjectMove(VSelf, World* world,
                        const fixedi32 velocity_x,
                        const fixedi32 velocity_y,
                        const fixedi32 velocity_z,
                        void* ctx) ALIAS("IPhysicsObject_move");
void IPhysicsObject_move(VSelf,
                         World* world,
                         const fixedi32 velocity_x,
                         const fixedi32 velocity_y,
                         const fixedi32 velocity_z,
                         void* ctx) {
    VSELF(PhysicsObject);
    if (self->flags.no_clip) {
        aabbOffset(&self->aabb, velocity_x, velocity_y, velocity_z);
        self->position.vx = (self->aabb.min.vx + self->aabb.max.vx) >> 1;
        self->position.vy = self->aabb.min.vy + self->config->y_offset - self->y_size;
        self->position.vz = (self->aabb.min.vz + self->aabb.max.vz) >> 1;
        return;
    }
    self->y_size *= 1638; // ONE * 0.4
    collideWithWorld(
        self,
        world,
        velocity_x,
        velocity_y,
        velocity_z,
        ctx
    );
}

void iPhysicsObjectMoveFlying(VSelf,
                              fixedi32 move_strafe,
                              fixedi32 move_forward,
                              const fixedi32 scaling) ALIAS("IPhysicsObject_moveFlying");
void IPhysicsObject_moveFlying(VSelf,
                               fixedi32 move_strafe,
                               fixedi32 move_forward,
                               const fixedi32 scaling) {
    VSELF(PhysicsObject);
    // move_strafe / BLOCK_SIZE
    // => move_strafe * (1 / BLOCK_SIZE);
    // => move_strafe * 0.0142857143
    // => (move_strafe * (ONE * 0.0142857143)) >> FIXED_POINT_SHIFT
    // => (move_strafe * 58.5142857143) >> FIXED_POINT_SHIFT
    // ~> (move_strafe * 59) >> FIXED_POINT_SHIFT
    const fixedi32 shifted_move_strafe = fixedMul(move_strafe, 59);
    const fixedi32 shifted_move_forward = fixedMul(move_forward, 59);
    fixedi32 dist = SquareRoot12(
        fixedMul(shifted_move_strafe, shifted_move_strafe)
        + fixedMul(shifted_move_forward, shifted_move_forward)
    );
    if (dist < 40) { // ONE * 0.01
        return;
    } else if (dist < ONE) {
        dist = ONE;
    }
    dist = (scaling << FIXED_POINT_SHIFT) / dist;
    move_strafe = fixedMul(move_strafe, dist);
    move_forward = fixedMul(move_forward, dist);
    // Adjust x/z contribution by yaw angle to make movement relative to facing direction
    const fixedi32 sin_yaw = isin(self->rotation.yaw >> FIXED_POINT_SHIFT);
    const fixedi32 cos_yaw = icos(self->rotation.yaw >> FIXED_POINT_SHIFT);
    self->velocity.vx += fixedMul(move_strafe, cos_yaw) - fixedMul(move_forward, sin_yaw);
    self->velocity.vz += fixedMul(move_forward, cos_yaw) + fixedMul(move_strafe, sin_yaw);
}

void iPhysicsObjectFall(VSelf, fixedi32 distance) ALIAS("IPhysicsObject_fall");
void IPhysicsObject_fall(UNUSED VSelf, UNUSED fixedi32 distance) {
    // Do nothing by default
}
