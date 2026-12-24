#pragma once
#include "types.hpp"
#include "conditions.hpp"
#include <cstdint>
#include <cmath>
#include <algorithm>

namespace npc {

// Forward declarations
struct AnatomyProfile;
struct AnimationCommand;

// Canonical bounds for all geometry dimensions
struct GeometryBounds {
    static constexpr int SHOULDER_W_MIN = 9;
    static constexpr int SHOULDER_W_MAX = 18;
    static constexpr int WAIST_W_MIN = 6;
    static constexpr int WAIST_W_MAX = 16;
    static constexpr int HIPS_W_MIN = 6;
    static constexpr int HIPS_W_MAX = 16;
    static constexpr int THIGH_THICK_MIN = 2;
    static constexpr int THIGH_THICK_MAX = 4;
    static constexpr int NECK_W_MIN = 2;
    static constexpr int NECK_W_MAX = 3;
    static constexpr int ARM_BASE_THICK_MIN = 2;
    static constexpr int ARM_BASE_THICK_MAX = 3;
    static constexpr int LEG_GAP_MIN = 0;
    static constexpr int LEG_GAP_MAX = 1;

    static constexpr int TOTAL_HEIGHT_MIN = 36;
    static constexpr int TOTAL_HEIGHT_MAX = 42;
    static constexpr int LEG_LEN_MIN = 13;
    static constexpr int LEG_LEN_MAX = 17;
    static constexpr int TORSO_H_MIN = 11;
    static constexpr int TORSO_H_MAX = 19;
    static constexpr int ARM_LEN_MIN = 13;
    static constexpr int ARM_LEN_MAX = 21;

    static constexpr int CHEST_CURVE_MIN = 0;
    static constexpr int CHEST_CURVE_MAX = 4;
};

// Integer offsets for explicit overrides. 0 means formula default.
struct GeometryOverride {
    int shoulder_w{0};
    int waist_w{0};
    int hips_w{0};
    int thigh_thick{0};
    int neck_w{0};
    int arm_base_thick{0};
    int leg_gap{0};
    int total_height{0};
    int leg_len{0};
    int torso_h{0};
    int arm_len{0};
    int chest_curve{0};

    bool operator==(const GeometryOverride& other) const = default;
};

// Core base body geometry calculated from anatomy parameters and optional overrides
struct BodyGeometry {
    // 7 horizontal / thickness values
    int shoulder_w{11};     // Shoulder width in pixels
    int waist_w{8};          // Waist width in pixels
    int hips_w{8};           // Hips/pelvis width in pixels
    int thigh_thick{3};      // Thigh thickness in pixels
    int neck_w{2};           // Neck width in pixels
    int arm_base_thick{2};   // Base arm thickness in pixels
    int leg_gap{0};          // Gap between legs (0 or 1) in pixels

    // 4 vertical / length values (computed in the same canonical function)
    int total_height{39};    // Total standing height (36 + round(h * 6))
    int leg_len{15};         // Leg length (13 + round(leg_ratio * 4))
    int torso_h{14};         // Torso height (max(11, total_height - 8 - 2 - leg_len))
    int arm_len{16};         // Arm length (torso_h + 2)

    // Morphological contour / female anatomy support (v0.3.4 / FR-05)
    int chest_curve{0};      // 0: Flat/Standard, 1..4: Pronounced chest volume/contour

    bool operator==(const BodyGeometry& other) const = default;
};

// Compute complete body geometry (all 11 values) from anatomy parameters and optional overrides.
// Implements exact canonical formulas from generator.cpp render().
inline BodyGeometry compute_full_geometry(
    float height,
    float mass,
    float musc,
    float leg_ratio,
    float torso_ratio = 0.5f,
    float arm_ratio = 0.5f,
    const GeometryOverride& ovr = {}
) {
    BodyGeometry geo;

    // 1. Seven widths / thicknesses
    geo.neck_w = (musc > 0.6f || mass > 0.7f) ? 3 : 2;
    geo.neck_w = std::clamp(geo.neck_w + ovr.neck_w, GeometryBounds::NECK_W_MIN, GeometryBounds::NECK_W_MAX);

    int raw_shoulder = 9 + static_cast<int>(std::round(musc * 4.0f + mass * 1.5f));
    geo.shoulder_w = std::clamp(raw_shoulder + ovr.shoulder_w, GeometryBounds::SHOULDER_W_MIN, GeometryBounds::SHOULDER_W_MAX);

    int raw_waist = 6 + static_cast<int>(std::round(mass * 4.5f + (1.0f - musc) * 1.0f));
    if (musc > 0.5f && mass < 0.6f) {
        raw_waist = std::min(raw_waist, geo.shoulder_w - 4); // Distinct V-taper for Gym Jim
    }
    geo.waist_w = std::clamp(raw_waist + ovr.waist_w, GeometryBounds::WAIST_W_MIN, GeometryBounds::WAIST_W_MAX);

    int raw_hips = std::max(geo.waist_w, 7 + static_cast<int>(std::round(mass * 3.5f)));
    geo.hips_w = std::clamp(raw_hips + ovr.hips_w, GeometryBounds::HIPS_W_MIN, GeometryBounds::HIPS_W_MAX);

    geo.leg_gap = (musc > 0.6f || mass < 0.35f) ? 1 : 0;
    geo.leg_gap = std::clamp(geo.leg_gap + ovr.leg_gap, GeometryBounds::LEG_GAP_MIN, GeometryBounds::LEG_GAP_MAX);

    int raw_thigh = 3;
    if (mass > 0.7f && musc > 0.5f) {
        raw_thigh = 4;
    } else if (mass < 0.3f && musc < 0.3f) {
        raw_thigh = 2; // Slim Jim
    }
    geo.thigh_thick = std::clamp(raw_thigh + ovr.thigh_thick, GeometryBounds::THIGH_THICK_MIN, GeometryBounds::THIGH_THICK_MAX);

    int raw_arm = (musc > 0.65f || mass > 0.75f) ? 3 : 2;
    geo.arm_base_thick = std::clamp(raw_arm + ovr.arm_base_thick, GeometryBounds::ARM_BASE_THICK_MIN, GeometryBounds::ARM_BASE_THICK_MAX);

    // 2. Four vertical / length values (exact match with generator.cpp lines 117-127)
    int raw_total_h = 36 + static_cast<int>(std::round(height * 6.0f));
    geo.total_height = std::clamp(raw_total_h + ovr.total_height, GeometryBounds::TOTAL_HEIGHT_MIN, GeometryBounds::TOTAL_HEIGHT_MAX);

    // Leg length is influenced by leg_ratio and inversely by torso_ratio (torso_ratio=0.5f gives 0 offset)
    int torso_adj = static_cast<int>(std::round((0.5f - torso_ratio) * 2.0f));
    int raw_leg_len = 13 + static_cast<int>(std::round(leg_ratio * 4.0f)) + torso_adj;
    geo.leg_len = std::clamp(raw_leg_len + ovr.leg_len, GeometryBounds::LEG_LEN_MIN, GeometryBounds::LEG_LEN_MAX);

    // Head is 8px, neck connection is 2px
    int raw_torso_h = geo.total_height - 8 - 2 - geo.leg_len;
    if (raw_torso_h < 11) raw_torso_h = 11;
    geo.torso_h = std::clamp(raw_torso_h + ovr.torso_h, GeometryBounds::TORSO_H_MIN, GeometryBounds::TORSO_H_MAX);

    // Arm length is torso_h + 2 by default, modulated by arm_ratio (arm_ratio=0.5f gives 0 offset)
    int arm_adj = static_cast<int>(std::round((arm_ratio - 0.5f) * 2.0f));
    int raw_arm_len = geo.torso_h + 2 + arm_adj;
    geo.arm_len = std::clamp(raw_arm_len + ovr.arm_len, GeometryBounds::ARM_LEN_MIN, GeometryBounds::ARM_LEN_MAX);

    // 3. Chest curve contour
    geo.chest_curve = std::clamp(ovr.chest_curve, GeometryBounds::CHEST_CURVE_MIN, GeometryBounds::CHEST_CURVE_MAX);

    return geo;
}

// Compute base body geometry from anatomy mass and muscularity (legacy helper)
inline BodyGeometry compute_geometry(float mass, float musc) {
    return compute_full_geometry(0.5f, mass, musc, 0.5f);
}

// -------------------------------------------------------------
// Clothing & Equipment Foundation Types (v0.3.3.1)
// -------------------------------------------------------------

// Rectangle in pixel space
struct PixelRect {
    int x{0};
    int y{0};
    int width{0};
    int height{0};

    bool operator==(const PixelRect& other) const = default;
};

// 2D anchor point
struct AnchorPoint {
    int x{0};
    int y{0};

    bool operator==(const AnchorPoint& other) const = default;
};

// Explicit rendering layer order (z-index) for modular layering
enum class LayerOrder : uint8_t {
    Background = 0,
    Undergarment,
    BaseBody,
    InnerClothing, // Shirt, pants
    OuterClothing, // Coat, vest
    Armor,
    Accessories,
    PhysicalConditions, // Bandages, blood, scars
    Count
};

// Placement of a single body part in a posed frame
struct BodyPartPlacement {
    PixelRect bounds;
    AnchorPoint origin;
    AnchorPoint attach_point;
    bool is_present{true}; // False if amputated (including cascade)
    LayerOrder base_layer{LayerOrder::BaseBody};

    bool operator==(const BodyPartPlacement& other) const = default;
};

// Complete posed placement for all 10 canonical body parts for one animation frame
struct PosedPlacement {
    // Array indexed by BodyPart enum (0..9)
    BodyPartPlacement parts[10];

    const BodyPartPlacement& get(BodyPart part) const {
        return parts[static_cast<size_t>(part)];
    }

    BodyPartPlacement& get(BodyPart part) {
        return parts[static_cast<size_t>(part)];
    }
};

namespace detail {

// Horizontal position along a bent limb, sampled once per pixel row.
// The final row is the wrist or ankle, shared by skin, clothes and attachments.
struct Limb {
    int x, y, length;
    int bend = 0, reach = 0;

    int at(int row) const {
        float u = std::clamp(float(row) / length, 0.f, 1.f);
        return x + int(std::round(u * reach + (1.f - std::abs(2*u - 1)) * bend));
    }
};

struct FramePose {
    int head_x, head_y, torso_h, lean, shoulder_w;
    Limb left_arm, right_arm, left_leg, right_leg;
};

inline FramePose frame_pose(const BodyGeometry& g, float posture, const AnimationCommand& cmd) {
    const float t = cmd.anim_time * cmd.speed;
    const int dir = cmd.direction == Direction::East ? 1 : cmd.direction == Direction::West ? -1 : 0;
    const auto px = [](float v) { return int(std::round(v)); };
    int rise = 0, tilt = 0, sway = 0, compress = 0;
    int shoulders = g.shoulder_w;
    int inset = 0;
    const int drop = posture > .2f ? px(posture * 1.5f) : 0;
    const int gap = 2 + g.leg_gap;
    Limb la{0, 0, g.arm_len - 2}, ra = la;
    Limb ll{16-gap, 0, g.leg_len - 1}, rl{16+gap, 0, g.leg_len - 1};

    switch (cmd.state) {
    case AnimationState::Idle: {
        // Keep time zero as the neutral pose for item exports.
        float breath = std::sin(t * 2.4f);
        rise = breath > .45f ? 1 : 0;
        la.reach = breath < -.55f ? -1 : 0;
        ra.reach = -la.reach;
        la.bend = -rise;
        ra.bend = rise;
        break;
    }
    case AnimationState::Walk:
    case AnimationState::Run: {
        bool run = cmd.state == AnimationState::Run;
        float phase = t * (run ? 12.f : 7.f);
        float stride = std::sin(phase), pass = std::cos(phase);
        rise = run ? px(2 * stride * stride) : -px(stride * stride);
        tilt = dir * (run ? 2 : 1);
        sway = dir ? 0 : -px(pass);
        if (dir) {
            shoulders = std::max(7, shoulders - 3);
            inset = shoulders / 2;
            ll.x = 15;
            rl.x = 17;
        }
        auto step = [&](Limb& leg, Limb& arm, int side) {
            float swing = side * stride;
            float lift = std::max(0.f, side * pass);
            leg.length -= px(lift * (run ? 5 : 3));
            leg.reach = dir ? dir * px((run ? 8 : 6) * swing - lift * 2) - side
                            : -side * px(lift);
            leg.bend = dir * px(lift * (run ? 5 : 3));
            arm.reach = dir ? dir * px(-(run ? 9 : 7) * swing + (run ? 1 : 0)) - side
                            : side * px(1 + swing);
            arm.bend = dir ? -dir * (run ? 3 : 1) : side;
            arm.length -= px(dir ? (run ? 4 : 1) + 2 * swing * swing
                                 : (run ? 4 : 2) * (1 + swing));
        };
        step(ll, la, -1);
        step(rl, ra, 1);
        break;
    }
    case AnimationState::Attack: {
        // Draw back, thrust quickly, then settle before the next strike.
        float phase = t * 7.f;
        float wind = std::sin(phase);
        float hit = std::max(0.f, -wind);
        hit = hit * hit * hit;
        int facing = dir ? dir : 1;
        inset = dir ? 3 : 1;
        tilt = facing * px(2 * hit - wind);
        rise = -px(hit * 2);
        ll.reach = -2;
        rl.reach = 2;
        Limb& strike = facing > 0 ? ra : la;
        Limb& guard = facing > 0 ? la : ra;
        strike.length = std::max(3, px(strike.length * (.65f - .39f * hit)));
        strike.reach = facing * px(6 * hit - 3 * wind);
        strike.bend = facing * px(2 * (1 - hit));
        guard.length = std::max(4, guard.length - 5);
        guard.bend = -2 * facing;
        guard.reach = facing * 2;
        break;
    }
    case AnimationState::Fall: {
        float u = std::clamp(t / .55f, 0.f, 1.f);
        float fall = u * u * (3 - 2 * u);
        compress = px((g.torso_h - 7) * fall);
        rise = -compress - px((g.leg_len - 5) * fall);
        tilt = (dir ? dir : -1) * px(4 * fall);
        ll.bend = -px(3 * fall);
        rl.bend = -ll.bend;
        ll.reach = -px(2 * fall);
        rl.reach = -ll.reach;
        la.reach = -px(4 * std::sin(u * 3.141593f));
        ra.reach = -la.reach;
        la.length = ra.length = std::min(la.length, g.torso_h + g.leg_len + rise - 3);
        break;
    }
    case AnimationState::Swim: {
        float wave = std::sin(t * 5.f), kick = std::cos(t * 10.f);
        rise = px(wave);
        tilt = dir * 2;
        la.length = ra.length = 6 + px(2 * wave);
        la.reach = -px(4 + 2 * std::cos(t * 5.f));
        ra.reach = -la.reach;
        la.bend = -1;
        ra.bend = 1;
        ll.length -= 4 + px(2 * kick);
        rl.length -= 4 - px(2 * kick);
        ll.reach = -dir * 4 - px(2 * kick);
        rl.reach = -dir * 4 + px(2 * kick);
        break;
    }
    }

    int head_y = 45 - g.total_height + drop - rise;
    int lean = px(posture * 1.5f) * dir + tilt + sway;
    int torso_h = g.torso_h - compress;
    la.y = ra.y = head_y + 9;
    la.x = 16 - shoulders / 2 - g.arm_base_thick + lean + inset;
    ra.x = 16 + shoulders / 2 + lean - inset;
    ll.y = rl.y = head_y + 8 + torso_h;
    // Compensate for changes in hip height while the supporting foot is planted.
    int support = cmd.state == AnimationState::Run || cmd.state == AnimationState::Swim
                ? 0 : rise + compress;
    for (auto limb : {&ll, &rl}) limb->length = std::max(2, limb->length + support);
    for (auto arm : {&la, &ra}) {
        arm->length = std::max(3, arm->length);
        arm->reach = std::clamp(arm->reach, -arm->x, 31 - g.arm_base_thick - arm->x);
    }
    return {13 + px(posture * 3.f) * dir + tilt + sway, head_y, torso_h, lean, shoulders, la, ra, ll, rl};
}
} // namespace detail

inline PosedPlacement compute_posed_placement(
    const BodyGeometry& geo, float posture, const PhysicalConditionSet& conditions,
    const AnimationCommand& cmd
) {
    PosedPlacement placement;
    const auto p = detail::frame_pose(geo, posture, cmd);
    auto place = [&](BodyPart part, PixelRect bounds, AnchorPoint anchor, bool parent = true) {
        auto& item = placement.get(part);
        item.bounds = bounds;
        item.origin = {bounds.x, bounds.y};
        item.attach_point = anchor;
        item.is_present = parent && !conditions.is_amputated(part);
    };
    place(BodyPart::Head, {p.head_x, p.head_y, 7, 8}, {p.head_x + 3, p.head_y + 7});
    place(BodyPart::Torso, {16 - p.shoulder_w/2, p.head_y+8, p.shoulder_w, p.torso_h},
          {16, p.left_leg.y});
    auto limb = [&](const detail::Limb& l, BodyPart part, BodyPart end, bool arm) {
        int width = arm ? geo.arm_base_thick : geo.thigh_thick;
        int offset = arm ? 0 : -width/2;
        int x = l.at(l.length), y = l.y + l.length;
        int mid = l.at(l.length/2), next = l.at((l.length+1)/2);
        int low = std::min({l.x, mid, next, x}), high = std::max({l.x, mid, next, x});
        place(part, {low + offset, l.y, width + high-low, l.length}, {x + (arm ? width/2 : 0), y});
        if (end == BodyPart::LeftFoot) offset -= cmd.direction == Direction::West ? 2 : 1;
        place(end, {x + offset, y, width + (arm ? 1 : 2), arm ? 2 : 1},
              {x, y}, placement.get(part).is_present);
    };
    limb(p.left_arm, BodyPart::LeftArm, BodyPart::LeftHand, true);
    limb(p.right_arm, BodyPart::RightArm, BodyPart::RightHand, true);
    limb(p.left_leg, BodyPart::LeftLeg, BodyPart::LeftFoot, false);
    limb(p.right_leg, BodyPart::RightLeg, BodyPart::RightFoot, false);
    return placement;
}

} // namespace npc
