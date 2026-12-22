#pragma once

#ifndef _PSXMC__STRUCTURE_PRIMITIVE__DIRECTION_H_
#define _PSXMC__STRUCTURE_PRIMITIVE__DIRECTION_H_

#include <psxgte.h>

#include "primitive.h"
#include "../../util/inttypes.h"

#define FACE_DIRECTION_COUNT 6
#define FACE_DIRECTION_COUNT_BITS 3
typedef enum FaceDirection {
    FACE_DIR_DOWN = 0,
    FACE_DIR_UP = 1,
    FACE_DIR_LEFT = 2,
    FACE_DIR_RIGHT = 3,
    FACE_DIR_BACK = 4,
    FACE_DIR_FRONT = 5
} FaceDirection;

static const u32 FACE_DIRECTION_RELATIVE_LEFT_INDICES = FACE_DIR_DOWN 
    | (FACE_DIR_UP << 3)
    | (FACE_DIR_BACK << 6)
    | (FACE_DIR_FRONT << 9)
    | (FACE_DIR_RIGHT << 12)
    | (FACE_DIR_LEFT << 15);
static const u32 FACE_DIRECTION_RELATIVE_RIGHT_INDICES = FACE_DIR_DOWN
    | (FACE_DIR_UP << 3)
    | (FACE_DIR_FRONT << 6)
    | (FACE_DIR_BACK << 9)
    | (FACE_DIR_LEFT << 12)
    | (FACE_DIR_RIGHT << 15);

#define faceDirectionRelativeLeft(dir) ((FACE_DIRECTION_RELATIVE_LEFT_INDICES >> (dir * 3)) & 0b111)
#define faceDirectionRelativeRight(dir) ((FACE_DIRECTION_RELATIVE_RIGHT_INDICES >> (dir * 3)) & 0b111)

// Negative Y up
extern const SVECTOR FACE_DIRECTION_NORMALS[FACE_DIRECTION_COUNT];
extern const SVECTOR FACE_DIRECTION_NORMALS_UNIT[FACE_DIRECTION_COUNT];
// Positive Y up
extern const SVECTOR FACE_DIRECTION_NORMALS_WORLD[FACE_DIRECTION_COUNT];
extern const SVECTOR FACE_DIRECTION_NORMALS_WORLD_UNIT[FACE_DIRECTION_COUNT];

extern const INDEX FACE_DIRECTION_INDICES[FACE_DIRECTION_COUNT];

/**
 * @brief Computes the direction opposing the given one. I.e returns
 *        @code FACE_DIR_LEFT@endcode if given @code FACE_DIR_RIGHT@endcode.
 *
 * @note Using bitwise XOR here, allows us to flip the least significant
 *       bit in the number. If we think of the face directions as opposing
 *       sequential pairs then apply XOR on the bitwise representations,
 *       we see the desired outcome:
 *       @code
 *       Name  | Index | XOR'd Index
 *       ------|-------|----------------------
 *       DOWN  | 0b000 | 0b000 ^ 0b001 = 0b001
 *       UP    | 0b001 | 0b001 ^ 0b001 = 0b000
 *       LEFT  | 0b010 | 0b010 ^ 0b001 = 0b011
 *       RIGHT | 0b011 | 0b011 ^ 0b001 = 0b010
 *       BACK  | 0b100 | 0b100 ^ 0b001 = 0b101
 *       FRONT | 0b101 | 0b101 ^ 0b001 = 0b100
 *       @endcode
 *
 * @param face_dir Current @code FaceDirection@endcode
 * @return Opposing @code FaceDirection@endcode
 */
#define faceDirectionOpposing(face_dir) ((FaceDirection) (((u8) (face_dir)) ^ 0b001))

/**
 * @brief Determines if two directions are facing along the same axis.
 * @note Using bitwise AND here, allows us to remove the least significant
 *       bit in the number. If we think of the face directions as opposing
 *       sequential pairs then apply AND on the bitwise representations,
 *       we see the desired outcome as equivance of pairs:
 *       @code
 *       Name  | Index | AND'd Index
 *       ------|-------|----------------------
 *       DOWN  | 0b000 | 0b000 & 0b110 = 0b000
 *       UP    | 0b001 | 0b001 & 0b110 = 0b000
 *       LEFT  | 0b010 | 0b010 & 0b110 = 0b010
 *       RIGHT | 0b011 | 0b011 & 0b110 = 0b010
 *       BACK  | 0b100 | 0b100 & 0b110 = 0b100
 *       FRONT | 0b101 | 0b101 & 0b110 = 0b100
 *       @endcode
 *
 * @param face_dir_a First @code FaceDirection@endcode
 * @param face_dir_b Second @code FaceDirection@endcode
 * @return @code true@endcode is facing along same axis, @code false@endcode otherwise
 */
#define faceDirectionIsSameAxis(face_dir_a, face_dir_b) ((((u8) (face_dir_a)) & 0b110) == (((u8) (face_dir_b)) & 0b110))

// [-1,1] => [0,1]
#define convertAxis(v,a) (((v).a + 1) >> 1)
/**
* @brief Converts a normal vector into its equivalent @code FaceDirection@endcode
* @param normal Normal vector instance of @code VECTOR@endcode,
*               @code SVECTOR@endcode or @code CVECTOR@endcode
* @return @code FaceDirection@endcode corresponding to normal
*/
#define faceDirectionFromNormal(normal) \
      ((convertAxis(normal, vy) | 0b000) * ((normal).vy & 0b1)) \
    | ((convertAxis(normal, vx) | 0b010) * ((normal).vx & 0b1)) \
    | ((convertAxis(normal, vz) | 0b100) * ((normal).vz & 0b1))

/**
* @brief For a given direction vector, finds the closest @code FaceDirection@endcode
* @param vec Normalised direction @code VECTOR@endcode instance
* @return @code FaceDirection@endcode corresponding to closes direction
*/
FaceDirection faceDirectionClosestNormal(const VECTOR vec);

#endif // _PSXMC__STRUCTURE_PRIMITIVE__DIRECTION_H_
