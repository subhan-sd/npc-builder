#include "npc/generator.hpp"
#include "npc/body_geometry.hpp"
#include <cmath>
#include <algorithm>

namespace npc {

HumanAppearance CharacterGenerator::generate_from_seed(uint64_t seed, uint32_t npc_id) {
    DeterministicRNG rng(seed);
    HumanAppearance app;
    app.npc_id = npc_id;
    app.appearance_seed = seed;
    app.generator_version = 2;

    app.body.height = rng.range_float(0.2f, 0.8f);
    app.body.body_mass = rng.range_float(0.1f, 0.9f);
    app.body.muscularity = rng.range_float(0.1f, 0.9f);
    app.body.posture = (rng.next_float() < 0.2f) ? rng.range_float(0.4f, 0.9f) : 0.0f;
    app.body.head_scale = rng.range_float(0.45f, 0.55f);
    app.body.torso_ratio = rng.range_float(0.45f, 0.55f);
    app.body.arm_ratio = rng.range_float(0.45f, 0.55f);
    app.body.leg_ratio = rng.range_float(0.45f, 0.55f);
    app.body.clamp();

    static const ColorRGBA skin_tones[] = {
        {217, 160, 120, 255}, // Base Trim/Gym Jim tone
        {240, 196, 154, 255}, // Pale tone
        {180, 125, 90, 255},  // Tanned tone
        {140, 90, 60, 255},   // Dark tone
        {100, 65, 45, 255},   // Deep bronze
        {235, 175, 140, 255}  // Warm peach
    };
    static const ColorRGBA hair_colors[] = {
        {73, 53, 47, 255},    // Dark brunette
        {119, 81, 59, 255},   // Chestnut brown
        {168, 121, 82, 255},  // Golden brown
        {200, 160, 95, 255},  // Blonde
        {145, 60, 40, 255},   // Auburn
        {160, 155, 150, 255}  // Silver grey
    };
    static const ColorRGBA eye_colors[] = {
        {50, 35, 30, 255}, {45, 70, 95, 255}, {55, 80, 50, 255}, {75, 50, 30, 255}
    };
    static const ColorRGBA shirt_colors[] = {
        {73, 106, 155, 255}, {140, 65, 60, 255}, {65, 105, 75, 255},
        {145, 120, 65, 255}, {95, 80, 110, 255}, {170, 165, 155, 255}
    };
    static const ColorRGBA pants_colors[] = {
        {55, 60, 75, 255}, {75, 60, 50, 255}, {50, 55, 50, 255}, {80, 80, 85, 255}
    };

    app.face.skin_color = skin_tones[rng.range_int(0, 5)];
    app.face.hair_color = hair_colors[rng.range_int(0, 5)];
    app.face.eye_color = eye_colors[rng.range_int(0, 3)];
    app.face.shirt_color = shirt_colors[rng.range_int(0, 5)];
    app.face.pants_color = pants_colors[rng.range_int(0, 3)];

    app.face.hair_style = static_cast<uint8_t>(rng.range_int(0, 3));
    app.face.eye_shape = static_cast<uint8_t>(rng.range_int(0, 2));
    app.face.eye_spacing = static_cast<uint8_t>(rng.range_int(1, 2));
    app.face.nose_shape = static_cast<uint8_t>(rng.range_int(0, 1));
    app.face.mouth_shape = static_cast<uint8_t>(rng.range_int(0, 1));
    app.face.expression = Expression::Neutral;

    return app;
}

struct ColorRamp {
    ColorRGBA highlight;
    ColorRGBA base;
    ColorRGBA shadow;
    ColorRGBA deep;
    ColorRGBA outline;
};

// 5-Color Ramp derived from Base Tone (Reference 1 Body Shape Studies)
static ColorRamp make_ramp(ColorRGBA base, ColorRGBA outline_tint = {73, 53, 47, 255}) {
    ColorRamp r;
    r.base = base;
    r.highlight = {
        static_cast<uint8_t>(std::min(255.0f, base.r * 1.14f + 16.0f)),
        static_cast<uint8_t>(std::min(255.0f, base.g * 1.14f + 16.0f)),
        static_cast<uint8_t>(std::min(255.0f, base.b * 1.14f + 16.0f)),
        base.a
    };
    r.shadow = {
        static_cast<uint8_t>(base.r * 0.78f),
        static_cast<uint8_t>(base.g * 0.70f),
        static_cast<uint8_t>(base.b * 0.67f),
        base.a
    };
    r.deep = {
        static_cast<uint8_t>(base.r * 0.58f),
        static_cast<uint8_t>(base.g * 0.48f),
        static_cast<uint8_t>(base.b * 0.44f),
        base.a
    };
    r.outline = outline_tint;
    return r;
}

namespace detail {
// Coordinates are relative to the bridge of the nose on X and the crown on Y.
// Draw one profile facing east and reflect all of its features for west.
static void draw_head(PixelBuffer& buf, const FaceConfiguration& f, Direction dir,
                      int cx, int top, ColorRamp skin, ColorRamp hair) {
    const auto [cut, fringe, beard] = HairModules::unpack(f.hair_style);
    const bool side = dir == Direction::East || dir == Direction::West;
    const bool back = dir == Direction::North;
    auto dot = [&](int x, int y, ColorRGBA color) {
        buf.set_pixel(cx + (dir == Direction::West ? -x : x), top + y, color);
    };
    auto line = [&](int l, int r, int y, ColorRGBA color) {
        for (int x = l; x <= r; ++x) dot(x, y, color);
    };
    const ColorRGBA gold{232,174,79,255};
    // Locks, gathered hair and woven tails behind the face.
    if (cut == 5 && side) {
        int x = -5;
        for (int y = -1; y <= 2; ++y) {
            int w = (y == -1 || y == 2) ? 1 : 2;
            line(x-w,x+w,y,hair.deep);
            line(x-w+1,x+w-1,y,hair.base);
        }
        dot(x-1,0,hair.highlight);
        dot(x+1,2,gold);
    }
    if (cut == 6 && side) {
        for (int y = 1; y <= 9; ++y) {
            int x = y < 4 ? -5 : -6;
            line(x-1,x+1,y,hair.deep);
            dot(x,y,y == 2 ? gold : hair.base);
        }
        dot(-7,10,hair.shadow);
    }
    for (int y = 0; y <= 7; ++y) {
        int w = y == 7 ? 1 : (y == 0 || y == 6 ? 2 : 3);
        line(-w,w,y,skin.base);
        dot(-w,y,skin.deep);
        dot(w,y,skin.shadow);
        if (y == 7) dot(0,y,skin.shadow);
    }
    if (cut) {
        int depth = back ? (cut == 3 ? 9 : cut == 2 ? 7 : 5) : 0;
        for (int y = -1; y <= depth; ++y) {
            int w = y == -1 ? 2 : (y > 5 && cut == 3 ? 4 : 3);
            line(-w,w,y,hair.deep);
            line(1-w,w-1,y,hair.base);
            dot(w-1,y,hair.shadow);
            if (y > 1 && y < depth) dot(-1,y,hair.shadow);
        }
        line(-2,0,0,hair.highlight);
        for (int sign : {-1,1}) {
            if (side && sign == 1) continue;
            int length = cut == 2 ? 6 : cut == 3 ? 9 : cut == 4 ? 4 : 2;
            if (side) length = std::max(length,5);
            for (int y = 1; y <= length; ++y) {
                int x = sign * (cut == 4 ? 4 + y%2 : length > 5 ? 4 : 3);
                dot(x,y,hair.deep);
                dot(x-sign,y,y == 2 ? hair.highlight : hair.base);
                if (side || cut == 4) dot(x-2*sign,y,hair.shadow);
            }
        }
        if (cut == 5 && !side) {
            const int y = back ? 2 : std::max(-top, -3);
            line(-1,1,y,hair.shadow);
            line(-2,2,y+1,hair.deep);
            line(-1,1,y+1,hair.base);
            dot(-1,y+1,hair.highlight);
            line(-1,1,y+2,gold);
        }
        if (cut == 6 && !side && !back) {
            for (int y = 2; y <= 8; ++y) {
                int x = y < 4 ? -4 : -5;
                line(x-1,x,y,hair.shadow);
                dot(x,y,y == 2 ? gold : hair.base);
            }
        }
        if (cut == 4) {
            line(-3,3,-1,hair.base);
            line(-2,1,-2,hair.shadow);
            for (int x : {-4,-1,3}) dot(x,0,hair.highlight);
        }
        if (!back) {
            int shift = side ? 1 : 0;
            if (fringe == 1) {
                line(-2+shift,1+shift,1,hair.base);
                dot(-2+shift,2,hair.shadow);
            } else if (fringe == 2) {
                line(-2+shift,2+shift,1,hair.shadow);
                dot(shift,1,hair.base);
                dot(1+shift,2,hair.base);
            } else if (fringe == 3) {
                for (int s : {-1,1}) {
                    dot(shift+s,1,hair.base);
                    dot(shift+2*s,1,hair.shadow);
                    dot(shift+2*s,2,hair.deep);
                }
            }
        }
        if (cut == 7 || (cut == 6 && back)) {
            for (int s : {-1,1}) {
                if ((side || cut == 6) && s == 1) continue;
                for (int y = 2; y <= 10; ++y) {
                    int x = cut == 6 ? 0 : s * (side ? 5 : 4);
                    line(x-1,x+1,y,hair.deep);
                    dot(x,y,y == 9 || y == 2 ? gold : hair.base);
                    if (y < 9) dot(x+(y%2 ? 1 : -1),y,hair.shadow);
                }
            }
        }
    }
    if (back) return;
    const auto mood = f.expression;
    for (int s : {-1,1}) {
        if (side && s < 0) continue;
        int x = s * f.eye_spacing;
        if (mood == Expression::InPain) {
            line(x-1,x+1,3,skin.deep);
        } else {
            dot(x,3,f.eye_color);
            if (f.eye_shape == 1) dot(x+s,3,f.eye_color);
            if (f.eye_shape == 2 || mood == Expression::Surprised) dot(x,2,f.eye_color);
        }
        if (mood == Expression::Angry) dot(x-s,2,hair.deep);
        if (mood == Expression::Sad) dot(x+s,2,skin.deep);
    }
    int nose = side ? 4 : 0;
    dot(nose,4,skin.shadow);
    if (f.nose_shape) dot(nose+(side ? 0 : 1),side ? 3 : 4,skin.deep);
    int mouth = side ? 2 : 0;
    if (beard) {
        for (int s : {-1,1}) {
            dot(mouth+s,5,hair.shadow);
            if (beard == 2) {
                dot(mouth+2*s,5,hair.deep);
                dot(mouth+2*s,6,hair.shadow);
            }
        }
        if (beard == 2) {
            line(mouth-1,mouth+1,7,hair.base);
            dot(mouth,8,hair.deep);
        }
    }
    int y = mood == Expression::Sad ? 5 : 6;
    dot(mouth,y,skin.deep);
    if (mood == Expression::Happy) dot(mouth,5,skin.base);
    if (f.mouth_shape) dot(mouth-1,y,skin.deep);
    if (mood == Expression::Happy || mood == Expression::Sad)
        for (int s : {-1,1}) dot(mouth+s,11-y,skin.deep);
    if (mood == Expression::Surprised || mood == Expression::InPain) dot(mouth,5,skin.deep);
}



// Oval portrait. Hair reaches the shoulders, with the face inset between locks.
// Positive X points toward the nose in profile. West mirrors the entire drawing.
static void draw_oval_head(PixelBuffer& buf, const FaceConfiguration& f, Direction dir,
                           int cx, int top, ColorRamp skin, ColorRamp hair, float scale) {
    auto [cut, fringe, beard] = HairModules::unpack(f.hair_style, HairModules::oval_version);
    bool side = dir == Direction::West || dir == Direction::East;
    bool back = dir == Direction::North;
    auto dot = [&](int x, int y, ColorRGBA c) {
        buf.set_pixel(cx + (dir == Direction::West ? -x : x), top + y, c);
    };
    auto span = [&](int l, int r, int y, ColorRGBA c) {
        for (int x = l; x <= r; ++x) dot(x,y,c);
    };
    const ColorRGBA gold{242,183,78,255};
    const ColorRGBA ribbon{144,45,58,255};
    auto braid = [&](int x, int start, int end) {
        for (int y = start; y <= end; ++y) {
            int shift = (y-start)%2 ? 1 : -1;
            span(x-1,x+1,y,hair.deep);
            dot(x,y,hair.base);
            dot(x+shift,y,shift > 0 ? hair.shadow : hair.highlight);
        }
        span(x-1,x+1,end,ribbon);
        dot(x,end,gold);
        dot(x,end+1,hair.base);
    };
    // Gathered bun, high tail, or single plait.
    if (cut == 5) {
        int x = side ? -5 : 0;
        int y = side ? 0 : -3;
        span(x-1,x+1,y,hair.shadow);
        span(x-2,x+2,y+1,hair.base);
        span(x-1,x,y+1,hair.highlight);
        span(x-2,x+2,y+2,ribbon);
    }
    if (cut == 6 || cut == 10) {
        int x = side ? -5 : back ? 0 : -4;
        if (cut == 10) braid(x,3,10);
        else for (int y = 0; y < 10; ++y) {
            int k = x - (y > 1) - (y > 6);
            span(k-1,k+1,y,hair.deep);
            dot(k,y,y == 1 ? gold : hair.base);
            if (y < 7) dot(k-1,y,hair.shadow);
        }
    }
    // Cheeks narrow to a short chin. Reserve an extra row for the brows.
    for (int y = 0; y < 8; ++y) {
        int w = (y == 7) ? 1 : (y == 6 || y == 0) ? 2 : 3;
        if (y == 5 && scale < 0.5f) w = 2;
        if (y == 7 && scale < 0.48f && !side) w = 0;
        int offset = side && y >= 5 ? 1 : 0;
        span(offset-w,offset+w,y,skin.base);
        dot(offset+w,y,skin.shadow);
        if (y >= 5) dot(offset-w,y,skin.shadow);
    }
    if (cut) {
        int end = back ? (cut == 3 || cut == 8 || cut == 11 ? 9 : cut == 1 ? 4 : 6) : 0;
        for (int y = -2; y <= end; ++y) {
            int w = y == -2 ? 2 : y == -1 ? 3 : 4;
            span(-w,w,y,hair.deep);
            span(1-w,w-1,y,hair.base);
            dot(w-1,y,hair.shadow);
            if (y > 1) dot((y/3)%2-1,y,hair.shadow);
        }
        span(-2,0,-1,hair.highlight);
        if (cut == 5 && !side) {
            span(-2,2,-2,hair.base);
            span(-1,0,-2,hair.highlight);
            span(-2,2,-1,ribbon);
            dot(0,-1,gold);
        }
        if (cut == 9) { // Braided coronet
            for (int x = -4; x <= 4; ++x) {
                int y = std::abs(x)/2-1;
                dot(x,y,x%2 ? hair.shadow : hair.highlight);
                dot(x,y-1,x%2 ? hair.base : hair.deep);
            }
            dot(0,-1,gold);
        }
        for (int s : {-1,1}) {
            if (side && s == 1) continue;
            int length = 3;
            switch (cut) {
                case 1: length = 2; break;
                case 2: length = 6; break;
                case 3: case 8: case 11: length = 9; break;
                case 4: length = 5; break;
                case 9: length = 4; break;
            }
            if (side) length = std::max(length,5);
            for (int y = 1; y <= length; ++y) {
                int wave = cut == 8 ? (y/2)%2 : cut == 4 ? y%2 : 0;
                int x = (4 + wave + (cut == 11 && y > 5)) * s;
                dot(x,y,hair.deep);
                dot(x-s,y,y == 2 || (wave && y == 6) ? hair.highlight : hair.base);
                if (side || y == 1 || (y >= 6 && !wave)) dot(x-2*s,y,hair.shadow);
                if (y == length && y > 5) dot(x-s,y+1,hair.shadow);
            }
            if (cut == 7) braid(4*s,3,9);
            if (cut == 11) { // Pearl fillet
                dot(4*s,3,gold);
                dot(4*s,4,skin.highlight);
            }
        }
        if (cut == 11) span(-3,3,0,gold);
        if (back && cut == 10) braid(0,4,10);
        if (back && cut == 6) span(-1,1,4,ribbon);
        if (!back) {
            int k = side ? 1 : 0;
            if (fringe == 1) {
                span(k-2,k,1,hair.base);
                dot(k-2,2,hair.shadow);
            } else if (fringe == 2) {
                span(k-2,k+2,1,hair.shadow);
                dot(k,1,hair.base);
            } else if (fringe == 3) {
                for (int s : {-1,1}) dot(k+s,1,hair.base);
            }
        }
    }
    if (back) return;
    auto mood = f.expression;
    for (int s : {-1,1}) {
        if (side && s < 0) continue;
        int x = s * f.eye_spacing;
        int brow = mood == Expression::Angry ? x-s : mood == Expression::Sad ? x+s : x;
        dot(brow,mood == Expression::Surprised ? 1 : 2,hair.deep);
        dot(x,3,mood == Expression::InPain ? skin.deep : f.eye_color);
        if (f.eye_shape == 1 || mood == Expression::InPain) dot(x+s,3,hair.deep);
        if (f.eye_shape == 2 && mood != Expression::InPain) dot(x+s,2,hair.deep);
    }
    int nose = side ? 4 : 0;
    dot(nose,4,skin.shadow);
    if (f.nose_shape) dot(side ? 4 : 1,side ? 3 : 4,skin.deep);
    int x = side ? 2 : 0;
    if (beard) {
        span(x-1,x+1,5,hair.shadow);
        if (beard == 2) {
            span(x-2,x+2,6,hair.shadow);
            span(x-1,x+1,7,hair.base);
            dot(x,8,hair.deep);
        }
    }
    ColorRGBA lip{skin.shadow.r, uint8_t(skin.deep.g*3/4), uint8_t(skin.deep.b+8),255};
    dot(x,6,lip);
    if (f.mouth_shape) dot(x-1,6,lip);
    if (mood == Expression::Happy) {
        dot(x-1,5,lip);
        dot(x+1,5,lip);
    } else if (mood == Expression::Sad) {
        dot(x,5,lip);
        dot(x+1,6,lip);
    } else if (mood == Expression::Surprised || mood == Expression::InPain) {
        dot(x,5,skin.deep);
    }
}

PixelBuffer render_internal(
    const HumanAppearance& app,
    const PhysicalConditionSet& cond,
    const AnimationCommand& cmd,
    const BodyGeometry* override_geo,
    const EquipmentLoadout* equipment,
    PixelBuffer* equipment_sprite,
    int age_years
) {
    PixelBuffer buf(CharacterGenerator::CANVAS_WIDTH, CharacterGenerator::CANVAS_HEIGHT, {0, 0, 0, 0});

    float h = app.body.height;
    float mass = app.body.body_mass;
    float musc = app.body.muscularity;
    float post = app.body.posture;

    BodyGeometry geo = override_geo ? *override_geo : compute_full_geometry(h, mass, musc, app.body.leg_ratio, app.body.torso_ratio, app.body.arm_ratio);

    const auto pose = frame_pose(geo, post, cmd);
    const auto& ll = pose.left_leg;
    const auto& rl = pose.right_leg;
    const auto& la = pose.left_arm;
    const auto& ra = pose.right_arm;
    int head_w = 7, head_h = 8, neck_w = geo.neck_w;
    int torso_h = pose.torso_h;
    int cx = CharacterGenerator::CANVAS_WIDTH / 2;
    int dir_sign = cmd.direction == Direction::East ? 1 : cmd.direction == Direction::West ? -1 : 0;
    int torso_lean_x = pose.lean;
    int head_x = pose.head_x, head_y = pose.head_y;
    int neck_y = head_y + head_h - 1;
    int torso_y = neck_y + 1;
    int hips_y = torso_y + torso_h;

    ColorRamp skin = make_ramp(app.face.skin_color);
    ColorRGBA aged_hair = app.face.hair_color;
    float gray = std::clamp((age_years - 40) / 40.0f, 0.0f, 1.0f);
    aged_hair.r = static_cast<uint8_t>(aged_hair.r * (1-gray) + 185 * gray);
    aged_hair.g = static_cast<uint8_t>(aged_hair.g * (1-gray) + 185 * gray);
    aged_hair.b = static_cast<uint8_t>(aged_hair.b * (1-gray) + 185 * gray);
    ColorRamp hair = make_ramp(aged_hair);

    // Anatomical profile widths from BodyGeometry (Ref 1: Trim, Gym, Slim, Chin Jim)
    int shoulder_w = pose.shoulder_w;
    int waist_w = geo.waist_w;
    int hips_w = geo.hips_w;

    // 1. LEGS & FEET RENDERING (thigh, knee, lateral calf curve, ankle pinch, foot platform)
    int thigh_thick = geo.thigh_thick;
    int leg_l_center = ll.x, leg_r_center = rl.x;

    // Left Leg
    if (!cond.is_amputated(BodyPart::LeftLeg)) {
        int cur_y = hips_y;
        int cur_h = ll.length + 1;
        int knee_y = cur_h * 4 / 10;
        int calf_y = cur_h * 7 / 10;

        for (int y = 0; y < cur_h; ++y) {
            int py = cur_y + y;
            int lw = thigh_thick;
            int lx = leg_l_center - lw / 2;

            if (geo.chest_curve > 0) {
                // Organic outer hip-to-thigh curve matching flared pelvis (Ref: Image 1)
                if (y == 0) {
                    // Flush with pelvic width (hx) at hip junction, maintaining central crotch gap
                    int outer_x = cx - std::max(hips_w, std::max(waist_w, shoulder_w - 3) + 1) / 2;
                    int inner_x = cx - 1;
                    lw = inner_x - outer_x + 1;
                    lx = outer_x;
                } else if (y == 1) {
                    int outer_x = cx - std::max(hips_w, std::max(waist_w, shoulder_w - 3) + 1) / 2;
                    int inner_x = cx - 1;
                    lw = inner_x - outer_x;
                    lx = outer_x;
                } else if (y < knee_y) {
                    lw = thigh_thick + ((y < 4 && thigh_thick < 4) ? 1 : 0);
                    lx = leg_l_center - lw / 2;
                } else if (y == knee_y) {
                    lw = std::max(2, thigh_thick - 1);
                    lx = leg_l_center - lw / 2;
                } else if (y <= calf_y) {
                    lw = thigh_thick + (musc > 0.4f || mass > 0.4f ? 1 : 0);
                    lx = leg_l_center - lw / 2 - 1; // Lateral swell
                } else {
                    lw = 2; // Ankle pinch
                    lx = leg_l_center - lw / 2;
                }
            } else {
                if (y < knee_y) {
                    lw = thigh_thick;
                } else if (y == knee_y) {
                    lw = std::max(2, thigh_thick - 1);
                } else if (y <= calf_y) {
                    lw = thigh_thick + (musc > 0.4f || mass > 0.4f ? 1 : 0);
                    lx -= 1; // Lateral swell
                } else {
                    lw = 2; // Ankle pinch
                }
            }

            lx += ll.at(y) - ll.x;
            buf.draw_span(py, lx, lx + lw - 1, skin.base, skin.outline, skin.shadow);
        }

        if (!cond.is_amputated(BodyPart::LeftFoot)) {
            int fy = cur_y + cur_h - 1;
            int fx = ll.at(cur_h - 1) - thigh_thick / 2 - (cmd.direction == Direction::West ? 2 : 1);
            int fw = thigh_thick + 2;
            buf.draw_span(fy, fx, fx + fw - 1, skin.shadow, skin.outline, skin.deep);
        }
    }

    // Right Leg
    if (!cond.is_amputated(BodyPart::RightLeg)) {
        int cur_y = hips_y;
        int cur_h = rl.length + 1;
        int knee_y = cur_h * 4 / 10;
        int calf_y = cur_h * 7 / 10;

        for (int y = 0; y < cur_h; ++y) {
            int py = cur_y + y;
            int rw = thigh_thick;
            int rx = leg_r_center - rw / 2;

            if (geo.chest_curve > 0) {
                // Organic outer hip-to-thigh curve matching flared pelvis (Ref: Image 1)
                if (y == 0) {
                    int inner_x = cx + 1;
                    int outer_x = cx + (std::max(hips_w, std::max(waist_w, shoulder_w - 3) + 1) - 1) / 2;
                    rw = outer_x - inner_x + 1;
                    rx = inner_x;
                } else if (y == 1) {
                    int inner_x = cx + 1;
                    int outer_x = cx + (std::max(hips_w, std::max(waist_w, shoulder_w - 3) + 1) - 1) / 2;
                    rw = outer_x - inner_x;
                    rx = inner_x;
                } else if (y < knee_y) {
                    rw = thigh_thick + ((y < 4 && thigh_thick < 4) ? 1 : 0);
                    rx = leg_r_center - rw / 2;
                } else if (y == knee_y) {
                    rw = std::max(2, thigh_thick - 1);
                    rx = leg_r_center - rw / 2;
                } else if (y <= calf_y) {
                    rw = thigh_thick + (musc > 0.4f || mass > 0.4f ? 1 : 0);
                    rx = leg_r_center - rw / 2;
                } else {
                    rw = 2;
                    rx = leg_r_center - rw / 2;
                }
            } else {
                if (y < knee_y) {
                    rw = thigh_thick;
                } else if (y == knee_y) {
                    rw = std::max(2, thigh_thick - 1);
                } else if (y <= calf_y) {
                    rw = thigh_thick + (musc > 0.4f || mass > 0.4f ? 1 : 0);
                } else {
                    rw = 2;
                }
            }

            rx += rl.at(y) - rl.x;
            buf.draw_span(py, rx, rx + rw - 1, skin.base, skin.outline, skin.shadow);
        }

        if (!cond.is_amputated(BodyPart::RightFoot)) {
            int fy = cur_y + cur_h - 1;
            int fx = rl.at(cur_h - 1) - thigh_thick / 2;
            int fw = thigh_thick + 2;
            buf.draw_span(fy, fx, fx + fw - 1, skin.shadow, skin.outline, skin.deep);
        }
    }

    // 2. TORSO RENDERING (Organic sloped shoulder transitions and natural curves)
    if (!cond.is_amputated(BodyPart::Torso)) {
        for (int y = 0; y < torso_h; ++y) {
            int py = torso_y + y;
            float progress = static_cast<float>(y) / static_cast<float>(torso_h);

            int cur_w;
            if (geo.chest_curve > 0) {
                // Organic Hourglass & Bust Contour for Female Morphology (Ref: Image 1)
                if (y == 0) {
                    cur_w = shoulder_w - 2;
                } else if (progress < 0.22f) {
                    // Upper shoulder slope
                    cur_w = shoulder_w;
                } else if (progress < 0.44f) {
                    // Bust mound expansion: breasts swell laterally based on chest_curve
                    float bust_p = (progress - 0.22f) / 0.22f;
                    float swell = std::sin(bust_p * 3.14159f);
                    int bust_bonus = (geo.chest_curve >= 3) ? 2 : (geo.chest_curve >= 1 ? 1 : 0);
                    cur_w = shoulder_w + static_cast<int>(std::round(swell * bust_bonus));
                } else if (progress < 0.72f) {
                    // Deep waist cinching (hourglass indentation creating visible gap to arms)
                    float waist_p = (progress - 0.44f) / 0.28f;
                    float waist_curve = (1.0f - std::cos(waist_p * 3.14159f)) * 0.5f;
                    int target_waist = std::max(waist_w, shoulder_w - 3);
                    if (mass > 0.65f) target_waist += 1;
                    cur_w = static_cast<int>(std::round(shoulder_w * (1.0f - waist_curve) + target_waist * waist_curve));
                } else {
                    // Smooth pelvic / hips flare expanding outwards
                    float hip_p = (progress - 0.72f) / 0.28f;
                    int target_waist = std::max(waist_w, shoulder_w - 3);
                    if (mass > 0.65f) target_waist += 1;
                    int target_hips = std::max(hips_w, target_waist + 1);
                    cur_w = static_cast<int>(std::round(target_waist * (1.0f - hip_p) + target_hips * hip_p));
                }
            } else {
                if (y == 0) {
                    // Row 0: Trapezius slope (narrower than full shoulder)
                    cur_w = shoulder_w - 2;
                } else if (progress < 0.45f) {
                    // Chest / Pectorals: reaches full shoulder at row 1, then gentle taper
                    float chest_p = (progress - 0.1f) / 0.35f;
                    cur_w = static_cast<int>(shoulder_w * (1.0f - std::max(0.0f, chest_p) * 0.15f));
                } else if (progress < 0.78f) {
                    // Waist & Abdomen
                    float waist_p = (progress - 0.45f) / 0.33f;
                    int chest_bot = static_cast<int>(shoulder_w * 0.85f);
                    cur_w = static_cast<int>(chest_bot * (1.0f - waist_p) + waist_w * waist_p);
                    if (mass > 0.65f) cur_w += static_cast<int>((1.0f - std::abs(waist_p - 0.5f) * 2.0f) * 2.5f);
                } else {
                    // Pelvis / Hips flare
                    float hip_p = (progress - 0.78f) / 0.22f;
                    cur_w = static_cast<int>(waist_w * (1.0f - hip_p) + hips_w * hip_p);
                }
            }

            int spine_offset = static_cast<int>(std::round(torso_lean_x * (1.0f - progress)));
            int tx = cx - cur_w / 2 + spine_offset;

            ColorRGBA mid_fill = skin.base;
            if (cmd.direction == Direction::North) {
                mid_fill = (progress < 0.4f) ? skin.base : skin.shadow;
            } else if (cmd.direction == Direction::East || cmd.direction == Direction::West) {
                mid_fill = (post > 0.3f && progress < 0.55f) ? skin.shadow : skin.base;
            }

            buf.draw_span(py, tx, tx + cur_w - 1, mid_fill, skin.outline, skin.shadow);

            // Subtle organic markers
            if (cmd.direction == Direction::South) {
                // Pectoral / Chest underline:
                if (geo.chest_curve > 0) {
                    // 3D Rounded Female Breast with Inverted-V Chevron Underbust (Ref: Image 4)
                    int bust_center_y = torso_h * 32 / 100;
                    int bust_bot_y = bust_center_y + 1;
                    int bust_under_y = bust_bot_y + 1;

                    // Subtle chest shading, avoiding bright isolated pixels.
                    if (y == bust_bot_y && cur_w >= 8) {
                        // Center sternum apex of the inverted-V cleft
                        buf.set_pixel(cx + spine_offset, py, skin.shadow);

                        // Base skin mounds
                        buf.set_pixel(cx - 1 + spine_offset, py, skin.base);
                        buf.set_pixel(cx + 1 + spine_offset, py, skin.base);

                        // Soft nipple/apex accent dot on breast mound
                        buf.set_pixel(cx - 2 + spine_offset, py, skin.shadow);
                        buf.set_pixel(cx + 2 + spine_offset, py, skin.shadow);
                    }
                    // Row 3: Inverted-V underbust chevron contour (`\_/\_/`)
                    else if (y == bust_under_y && cur_w >= 8 && geo.chest_curve >= 2) {
                        int r = (geo.chest_curve >= 3) ? 3 : 2;
                        // Left underbust curve: drops from apex at cx, sweeps outward
                        for (int bx = cx - r; bx < cx - 1; ++bx) {
                            buf.set_pixel(bx + spine_offset, py, skin.shadow);
                        }
                        // Center sternum rises upward (V notch) -> base skin tone
                        buf.set_pixel(cx + spine_offset, py, skin.base);

                        // Right underbust curve
                        for (int bx = cx + 2; bx <= cx + r; ++bx) {
                            buf.set_pixel(bx + spine_offset, py, skin.shadow);
                        }

                        // For chest_curve >= 4: extra deep shadow crease
                        if (geo.chest_curve >= 4) {
                            buf.set_pixel(cx - 2 + spine_offset, py, skin.deep);
                            buf.set_pixel(cx + 2 + spine_offset, py, skin.deep);
                        }
                    }
                } else if (y == torso_h * 38 / 100 && musc > 0.45f && cur_w >= 8) {
                    // 1 dot under each peck for muscular male
                    buf.set_pixel(cx - 2 + spine_offset, py, skin.shadow);
                    buf.set_pixel(cx + 2 + spine_offset, py, skin.shadow);
                }
                // Abdominal midline seam
                if (y >= torso_h * 48 / 100 && y <= torso_h * 72 / 100 && musc > 0.55f && geo.chest_curve == 0) {
                    buf.set_pixel(cx + spine_offset, py, skin.shadow);
                    if (y % 3 == 0 && cur_w >= 7) {
                        buf.set_pixel(cx - 1 + spine_offset, py, skin.highlight);
                    }
                }
                // Navel for Chin Jim
                if (mass > 0.65f && y == torso_h * 65 / 100) {
                    buf.set_pixel(cx + spine_offset, py, skin.deep);
                }
            } else if ((cmd.direction == Direction::East || cmd.direction == Direction::West) && geo.chest_curve > 0) {
                // Lateral chest contour in profile view (side projection)
                if (y >= torso_h * 30 / 100 && y <= torso_h * 42 / 100) {
                    int front_x = (cmd.direction == Direction::East) ? (tx + cur_w - 1) : tx;
                    buf.set_pixel(front_x, py, skin.highlight);
                    if (geo.chest_curve >= 2) {
                        int under_x = (cmd.direction == Direction::East) ? (front_x - 1) : (front_x + 1);
                        buf.set_pixel(under_x, py, skin.shadow);
                    }
                }
            }
        }
        if (geo.chest_curve == 0) {
            buf.draw_span(hips_y - 1, cx - hips_w / 2, cx - hips_w / 2 + hips_w - 1, skin.shadow, skin.outline, skin.deep);
        } else {
            // For female morphology (Ref: Image 1):
            // Smooth pelvic flare with hip dimples / inguinal creases
            int pelvic_w = std::max(hips_w, std::max(waist_w, shoulder_w - 3) + 1);
            int hx = cx - pelvic_w / 2;
            buf.draw_span(hips_y - 1, hx, hx + pelvic_w - 1, skin.base, skin.outline, skin.shadow);

        }
    }

    // 3. NECK & TRAPEZIUS
    int neck_offset = static_cast<int>(std::round(torso_lean_x * 0.9f));
    buf.draw_span(neck_y, cx - neck_w / 2 + neck_offset, cx - neck_w / 2 + neck_w - 1 + neck_offset, skin.shadow, skin.outline, skin.shadow);

    // 4. ARMS & HANDS (Deltoid attaches at row 1, seamlessly aligned with shoulder slope)
    int arm_base_thick = geo.arm_base_thick;
    int arm_y = la.y;
    int arm_l_x = la.x, arm_r_x = ra.x;

    // Left Arm
    if (!cond.is_amputated(BodyPart::LeftArm)) {
        int ay = arm_y;
        int arm_len = la.length + 2;
        for (int y = 0; y < arm_len - 2; ++y) {
            int py = ay + y;
            int cur_w = arm_base_thick;
            int ax = la.at(y);

            if (y == 0 || y == 1) {
                // Deltoid bulb
                cur_w = arm_base_thick + (musc > 0.4f ? 1 : 0);
                ax -= (musc > 0.4f ? 1 : 0);
            } else if (y == arm_len / 2) {
                // Elbow
                cur_w = std::max(2, arm_base_thick - 1);
            } else if (y == arm_len / 2 + 1 && musc > 0.4f) {
                // Forearm swell
                cur_w = arm_base_thick;
            }

            ColorRGBA fill = skin.base;
            buf.draw_span(py, ax, ax + cur_w - 1, fill, skin.outline, skin.shadow);
        }
        if (!cond.is_amputated(BodyPart::LeftHand)) {
            int hand_x = la.at(la.length);
            int hy = ay + arm_len - 2;
            buf.draw_span(hy, hand_x, hand_x + arm_base_thick, skin.base, skin.outline, skin.shadow);
            buf.set_pixel(hand_x - (cmd.direction == Direction::West ? 1 : 0), hy, skin.shadow); // Thumb
            buf.set_pixel(hand_x + arm_base_thick / 2, hy + 1, skin.deep);
        }
    }

    // Right Arm
    if (!cond.is_amputated(BodyPart::RightArm)) {
        int ay = arm_y;
        int arm_len = ra.length + 2;
        for (int y = 0; y < arm_len - 2; ++y) {
            int py = ay + y;
            int cur_w = arm_base_thick;
            int ax = ra.at(y);

            if (y == 0 || y == 1) {
                cur_w = arm_base_thick + (musc > 0.4f ? 1 : 0);
            } else if (y == arm_len / 2) {
                cur_w = std::max(2, arm_base_thick - 1);
            } else if (y == arm_len / 2 + 1 && musc > 0.4f) {
                cur_w = arm_base_thick;
            }

            ColorRGBA fill = skin.base;
            buf.draw_span(py, ax, ax + cur_w - 1, fill, skin.outline, skin.shadow);
        }
        if (!cond.is_amputated(BodyPart::RightHand)) {
            int hand_x = ra.at(ra.length);
            int hy = ay + arm_len - 2;
            buf.draw_span(hy, hand_x, hand_x + arm_base_thick, skin.base, skin.outline, skin.shadow);
            buf.set_pixel(hand_x + arm_base_thick + (cmd.direction == Direction::East ? 0 : -1), hy, skin.shadow);
            buf.set_pixel(hand_x + arm_base_thick / 2, hy + 1, skin.deep);
        }
    }

    // 5. HEAD & FACIAL FEATURES
    if (app.generator_version != HairModules::version && app.generator_version != HairModules::oval_version && !cond.is_amputated(BodyPart::Head)) {
        buf.draw_span(head_y, head_x + 1, head_x + head_w - 2, skin.base, skin.outline, skin.shadow);
        for (int y = 1; y <= 5; ++y) {
            buf.draw_span(head_y + y, head_x, head_x + head_w - 1, (y <= 2 ? skin.highlight : skin.base), skin.outline, skin.shadow);
        }
        buf.draw_span(head_y + 6, head_x + 1, head_x + head_w - 2, skin.base, skin.outline, skin.shadow);
        buf.draw_span(head_y + 7, head_x + 2, head_x + head_w - 3, skin.shadow, skin.outline, skin.deep);

        // HAIR SILHOUETTE
        if (app.face.hair_style > 0) {
            buf.draw_span(head_y - 1, head_x + 1, head_x + head_w - 2, hair.highlight, hair.outline, hair.outline);
            buf.draw_span(head_y, head_x, head_x + head_w - 1, hair.base, hair.outline, hair.shadow);
            buf.set_pixel(head_x + 1, head_y + 1, hair.base);
            buf.set_pixel(head_x + head_w - 2, head_y + 1, hair.shadow);

            if (app.face.hair_style >= 2) {
                buf.set_pixel(head_x, head_y + 2, hair.outline);
                buf.set_pixel(head_x + head_w - 1, head_y + 2, hair.shadow);
            }
            if (app.face.hair_style == 3) {
                buf.draw_span(head_y + 5, head_x - 1, head_x, hair.shadow, hair.outline, hair.deep);
                buf.draw_span(head_y + 5, head_x + head_w - 1, head_x + head_w, hair.deep, hair.deep, hair.outline);
            }
            if (cmd.direction == Direction::North) {
                for (int y = 0; y <= 5; ++y) {
                    buf.draw_span(head_y + y, head_x, head_x + head_w - 1, hair.base, hair.outline, hair.shadow);
                }
            }
        }

        // DIRECTION AWARE FACIAL DETAILS
        if (cmd.direction != Direction::North) {
            int eye_y = head_y + 3;
            int eye_l_x = head_x + 1;
            int eye_r_x = head_x + head_w - 2;

            if (cmd.direction == Direction::South) {
                buf.set_pixel(eye_l_x, eye_y, app.face.eye_color);
                buf.set_pixel(eye_r_x, eye_y, app.face.eye_color);
                buf.set_pixel(head_x + head_w / 2, eye_y + 1, skin.shadow);

                int mouth_y = head_y + 5;
                int mouth_x = head_x + head_w / 2;
                ColorRGBA m_col = skin.deep;
                switch (app.face.expression) {
                    case Expression::Happy:
                        buf.set_pixel(mouth_x - 1, mouth_y - 1, m_col);
                        buf.set_pixel(mouth_x, mouth_y, m_col);
                        buf.set_pixel(mouth_x + 1, mouth_y - 1, m_col);
                        break;
                    case Expression::Sad:
                    case Expression::InPain:
                        buf.set_pixel(mouth_x - 1, mouth_y, m_col);
                        buf.set_pixel(mouth_x, mouth_y - 1, m_col);
                        buf.set_pixel(mouth_x + 1, mouth_y, m_col);
                        break;
                    case Expression::Angry:
                        buf.set_pixel(eye_l_x, eye_y - 1, hair.outline);
                        buf.set_pixel(eye_r_x, eye_y - 1, hair.outline);
                        buf.set_pixel(mouth_x, mouth_y, m_col);
                        break;
                    default:
                        buf.set_pixel(mouth_x, mouth_y, m_col);
                        break;
                }
            } else if (cmd.direction == Direction::East) {
                buf.set_pixel(head_x + head_w - 2, eye_y, app.face.eye_color);
                buf.set_pixel(head_x + head_w, eye_y + 1, skin.shadow);
                buf.set_pixel(head_x + 1, eye_y + 1, skin.shadow);
            } else if (cmd.direction == Direction::West) {
                buf.set_pixel(head_x + 1, eye_y, app.face.eye_color);
                buf.set_pixel(head_x - 1, eye_y + 1, skin.shadow);
                buf.set_pixel(head_x + head_w - 2, eye_y + 1, skin.shadow);
            }
        }
    }

    if (app.generator_version == HairModules::version && !cond.is_amputated(BodyPart::Head))
        draw_head(buf, app.face, cmd.direction, head_x + 3, head_y, skin, hair);
    if (app.generator_version == HairModules::oval_version && !cond.is_amputated(BodyPart::Head))
        draw_oval_head(buf, app.face, cmd.direction, head_x + 3, head_y, skin, hair, app.body.head_scale);
    if (age_years >= 60 && !cond.is_amputated(BodyPart::Head) && cmd.direction != Direction::North) {
        if (cmd.direction == Direction::South) {
            buf.set_pixel(head_x + 1, head_y + 4, skin.shadow);
            buf.set_pixel(head_x + head_w - 2, head_y + 4, skin.shadow);
        } else {
            buf.set_pixel(head_x + (cmd.direction == Direction::East ? 5 : 1), head_y + 4, skin.shadow);
        }
    }

    // Procedural item sprites are drawn in body-relative coordinates, after the
    // anatomy and before wounds. Each item has its own silhouette and details.
    if (equipment_sprite) equipment_sprite->resize(buf.width, buf.height, {0, 0, 0, 0});
    if (equipment) {
        // Generate each item into its own transparent sprite before compositing.
        PixelBuffer item_layer(buf.width, buf.height, {0, 0, 0, 0});
        auto composite_item = [&]() {
            for (int y = 0; y < buf.height; ++y)
                for (int x = 0; x < buf.width; ++x)
                {
                    auto pixel = item_layer.get_pixel(x, y);
                    buf.set_pixel(x, y, pixel);
                    if (equipment_sprite) equipment_sprite->set_pixel(x, y, pixel);
                }
            item_layer.resize(buf.width, buf.height, {0, 0, 0, 0});
        };
        const int shirt_style = std::min<int>(equipment->shirt, 6);
        const int pants_style = std::min<int>(equipment->pants, 6);
        const int armor_style = std::min<int>(equipment->armor, 6);
        const int boots_style = std::min<int>(equipment->boots, 6);
        const bool front = cmd.direction == Direction::South;
        const bool back = cmd.direction == Direction::North;
        const ColorRGBA dark{44, 36, 42, 255};
        const ColorRGBA seam{218, 187, 128, 255};
        ColorRGBA shirt_color = shirt_style == 4 ? ColorRGBA{154, 130, 92, 255} :
                                shirt_style == 5 ? ColorRGBA{201, 187, 151, 255} :
                                shirt_style == 6 ? ColorRGBA{125, 48, 48, 255} : app.face.shirt_color;
        const auto& house = equipment->livery;
        auto cloth = make_ramp(house.shirt ? house.cloth : shirt_color);
        const auto accent = make_ramp(house.trim);
        const auto border = make_ramp(house.cloth).deep;
        ColorRGBA pants_color = pants_style == 4 ? ColorRGBA{98, 101, 70, 255} :
                                pants_style == 5 ? ColorRGBA{133, 103, 74, 255} :
                                pants_style == 6 ? ColorRGBA{96, 55, 61, 255} : app.face.pants_color;
        auto trousers = make_ramp(pants_color);
        auto garment_span = [&](int y, int center, int width, ColorRGBA fill, ColorRGBA edge) {
            if (width > 0) item_layer.draw_span(y, center - width / 2, center - width / 2 + width - 1,
                                         fill, edge, edge);
        };
        // Keep heraldic marks inside the item even during a fall or lean.
        auto badge = [&](int y, int center) {
            if ((!front && !back) || house.badge == Livery::Badge::None) return;
            constexpr int masks[][5] = {
                {0,0,0,0,0}, {4,4,31,4,4}, {4,10,17,10,4}, {0,21,31,14,0}
            };
            const int index = static_cast<int>(house.badge);
            if (index < 1 || index > 3) return;
            // A one-pixel border separates the device from two-tone fabric.
            for (int pass = 0; pass < 2; ++pass) {
                for (int row = 0; row < 5; ++row) {
                    for (int col = 0; col < 5; ++col) {
                        if (!(masks[index][row] & (1 << col))) continue;
                        int x = center + col - 2;
                        int py = y + row;
                        if (!item_layer.get_pixel(x,py).a) continue;
                        if (pass == 1) {
                            item_layer.set_pixel(x,py,house.trim);
                            continue;
                        }
                        for (int sign : {-1,1}) {
                            if (item_layer.get_pixel(x+sign,py).a)
                                item_layer.set_pixel(x+sign,py,border);
                            if (item_layer.get_pixel(x,py+sign).a)
                                item_layer.set_pixel(x,py+sign,border);
                        }
                    }
                }
            }
        };
        if (shirt_style && !cond.is_amputated(BodyPart::Torso)) {
            // In profile the far sleeve passes behind the chest.
            bool side_stride = dir_sign && (cmd.state == AnimationState::Walk || cmd.state == AnimationState::Run);
            auto draw_sleeve = [&](const Limb& arm, BodyPart part) {
                if (cond.is_amputated(part)) return;
                int sleeve = (shirt_style == 2 || shirt_style == 6) ? std::max(2, (arm.length + 2) / 3) : arm.length - 1;
                for (int y = 0; y < sleeve; ++y)
                    garment_span(arm.y + y, arm.at(y) + arm_base_thick / 2,
                                 arm_base_thick + (y < 2 || side_stride ? 1 : 0), cloth.base, cloth.shadow);
                item_layer.draw_hline(arm.at(sleeve - 1), arm.y + sleeve - 1, arm_base_thick, house.shirt ? house.trim : cloth.highlight);
            };
            if (side_stride) {
                if (dir_sign > 0) draw_sleeve(la, BodyPart::LeftArm);
                else draw_sleeve(ra, BodyPart::RightArm);
            }
            // Tunic, short-sleeve shirt, or long-sleeve coat. The stepped
            // outline is independent of the underlying skin pixels.
            for (int y = 1; y < torso_h; ++y) {
                float p = static_cast<float>(y) / std::max(1, torso_h - 1);
                int w = p < 0.3f ? shoulder_w : (p < 0.72f ? std::max(6, waist_w + 1) : std::max(hips_w, waist_w + 1));
                if (shirt_style == 1 && p > 0.78f) ++w;
                if ((shirt_style == 3 || shirt_style == 5) && p > 0.7f) w += 2;
                if (shirt_style == 4 && p > 0.8f) w += 1;
                int lean = static_cast<int>(std::round(torso_lean_x * (1.0f - p)));
                int center = cx + lean;
                garment_span(torso_y + y, center, w, cloth.base, cloth.shadow);
                if (house.shirt) {
                    for (int col = 1; col < w-1; ++col) {
                        int dx = col - w/2;
                        bool right = back ? dx < 0 : dx >= 0;
                        bool contrast = false;
                        switch (house.pattern) {
                            case Livery::Pattern::Plain: break;
                            case Livery::Pattern::Halved: contrast = right; break;
                            case Livery::Pattern::Quartered: contrast = right != (y >= torso_h/2); break;
                            case Livery::Pattern::Chevron:
                                contrast = std::abs(y - torso_h/2 + std::abs(dx)) <= 1;
                                break;
                        }
                        if (contrast) item_layer.set_pixel(center+dx,torso_y+y,accent.shadow);
                    }
                }
            }
            if (!side_stride || dir_sign < 0) draw_sleeve(la, BodyPart::LeftArm);
            if (!side_stride || dir_sign > 0) draw_sleeve(ra, BodyPart::RightArm);
            if (front) {
                // Collar and item-specific trim.
                item_layer.set_pixel(cx - 1 + torso_lean_x, torso_y + 1, cloth.highlight);
                item_layer.set_pixel(cx + torso_lean_x, torso_y + 2, cloth.highlight);
                if (shirt_style == 3)
                    for (int y = torso_y + 3; y < hips_y - 1; ++y) item_layer.set_pixel(cx, y, cloth.shadow);
                if (shirt_style == 1) item_layer.draw_hline(cx - 2, hips_y - 2, 4, house.shirt ? house.trim : seam);
                if (shirt_style == 4) {
                    item_layer.draw_hline(cx - 3, hips_y - 3, 6, dark);
                    item_layer.set_pixel(cx, hips_y - 3, house.shirt ? house.trim : seam);
                    item_layer.set_pixel(cx, torso_y + 3, dark);
                }
                if (shirt_style == 5) {
                    for (int y = torso_y + 3; y < hips_y - 2; y += 3) item_layer.set_pixel(cx, y, cloth.shadow);
                }
                if (shirt_style == 6 && !house.shirt) {
                    for (int y = torso_y + 3; y < hips_y - 2; ++y) item_layer.set_pixel(cx, y, house.shirt ? house.trim : seam);
                    item_layer.draw_hline(cx - 2, torso_y + 5, 5, house.shirt ? house.trim : seam);
                }
            } else if (back && shirt_style == 3) {
                for (int y = torso_y + 3; y < hips_y - 1; ++y) item_layer.set_pixel(cx, y, cloth.shadow);
            }
            if (house.shirt) badge(torso_y + 2, cx);
        }
        composite_item();
        if (pants_style) {
            // Trousers, shorts and wide work pants, separately posed per leg.
            auto draw_leg = [&](const Limb& leg, BodyPart part) {
                if (cond.is_amputated(part)) return;
                int height = leg.length;
                int length = pants_style == 2 ? std::max(2, height / 2) : pants_style == 5 ? std::max(3, height * 2 / 3) : height;
                for (int y = 0; y < length; ++y) {
                    int center = leg.at(y);
                    int w = thigh_thick + ((pants_style == 3 || pants_style == 5) ? 2 : 1);
                    if (pants_style == 1 && y > height * 2 / 3) w = std::max(3, w - 1);
                    ColorRGBA fill = pants_style == 6 && part == BodyPart::RightLeg ? ColorRGBA{151, 134, 92, 255} : trousers.base;
                    garment_span(hips_y + y, center, w, fill, trousers.shadow);
                    if (pants_style == 4 && y > height / 2 && y % 3 == 0)
                        item_layer.set_pixel(center, hips_y + y, seam);
                }
                if (pants_style == 2 || pants_style == 3 || pants_style == 5)
                    garment_span(hips_y + length - 1, leg.at(length - 1), thigh_thick + 1, trousers.highlight, trousers.shadow);
            };
            draw_leg(ll, BodyPart::LeftLeg);
            draw_leg(rl, BodyPart::RightLeg);
            if (!cond.is_amputated(BodyPart::Torso)) {
                garment_span(hips_y - 1, cx, std::max(hips_w, 7), trousers.base, trousers.shadow);
                if (front) item_layer.set_pixel(cx, hips_y - 1, seam);
            }
        }
        composite_item();
        if (armor_style && !cond.is_amputated(BodyPart::Torso)) {
            // Leather vest, metal cuirass, or plated armor with pauldrons.
            ColorRGBA base = armor_style == 1 ? ColorRGBA{126, 83, 58, 255} :
                             armor_style == 2 ? ColorRGBA{132, 153, 165, 255} :
                             armor_style == 4 ? ColorRGBA{127, 133, 129, 255} :
                             armor_style == 5 ? ColorRGBA{160, 143, 108, 255} :
                             armor_style == 6 ? ColorRGBA{100, 66, 52, 255} : ColorRGBA{101, 113, 139, 255};
            if (house.armor) base = house.metal;
            auto plate = make_ramp(base);
            const int top = torso_y + 2, bottom = hips_y - 2;
            for (int y = top; y < bottom; ++y) {
                int w = std::max(5, shoulder_w - 3);
                if (y >= bottom - 2) w = std::max(5, w - 2);
                int lean = static_cast<int>(std::round(torso_lean_x * (1.0f - float(y - torso_y) / std::max(1, torso_h))));
                garment_span(y, cx + lean, w, plate.base, plate.shadow);
            }
            if (armor_style >= 4) {
                for (int y = top + 1; y < bottom - 1; ++y) {
                    int half = std::max(2, (shoulder_w - 5) / 2);
                    for (int x = cx - half; x <= cx + half; ++x) {
                        if (armor_style == 4 && (x + y) % 2 == 0) item_layer.set_pixel(x, y, plate.shadow);
                        if (armor_style == 5 && (x - cx) % 2 == 0) item_layer.set_pixel(x, y, plate.shadow);
                        if (armor_style == 6 && y % 3 == 0 && (x - cx) % 2 == 0) item_layer.set_pixel(x, y, house.armor ? house.trim : seam);
                    }
                }
            }
            if (front || back) {
                if (armor_style == 1) {
                    for (int y = top + 1; y < bottom - 1; ++y) item_layer.set_pixel(cx, y, plate.shadow);
                    item_layer.draw_hline(cx - 2, bottom - 1, 4, house.armor ? house.trim : seam);
                } else {
                    item_layer.draw_hline(cx - 2, top + 1, 4, plate.highlight);
                    item_layer.draw_hline(cx - 2, bottom - 1, 4, plate.shadow);
                    if (armor_style == 3 && !house.armor) {
                        item_layer.set_pixel(cx, top + 3, house.armor ? house.trim : seam);
                        item_layer.draw_hline(cx - 1, top + 4, 3, house.armor ? house.trim : seam);
                    }
                }
            }
            if (armor_style == 3) {
                if (!cond.is_amputated(BodyPart::LeftArm))
                    garment_span(arm_y, arm_l_x + arm_base_thick / 2, arm_base_thick + 3, house.armor ? house.trim : plate.highlight, plate.shadow);
                if (!cond.is_amputated(BodyPart::RightArm))
                    garment_span(arm_y, arm_r_x + arm_base_thick / 2, arm_base_thick + 3, house.armor ? house.trim : plate.highlight, plate.shadow);
            }
            if (house.armor) {
                for (int y = top; y < bottom; ++y) {
                    int lean = static_cast<int>(std::round(torso_lean_x * (1.0f - float(y-torso_y)/torso_h)));
                    int center = cx + lean;
                    if (y == top || y == bottom-1)
                        item_layer.draw_hline(center-2, y, 5, house.trim);
                    else if ((front || back) && house.badge != Livery::Badge::None)
                        item_layer.draw_hline(center-2, y, 5, house.cloth);
                    else
                        item_layer.set_pixel(center+dir_sign, y, house.cloth);
                }
                badge(top + 1, cx);
            }
        }
        composite_item();
        if (boots_style) {
            // Ankle boots, tall riding boots or metal greaves.
            ColorRGBA base = (boots_style == 3 || boots_style == 6) ? ColorRGBA{102, 119, 132, 255} :
                             boots_style == 4 ? ColorRGBA{120, 85, 54, 255} :
                             boots_style == 5 ? ColorRGBA{129, 110, 85, 255} : ColorRGBA{100, 67, 48, 255};
            auto boot = make_ramp(base);
            auto draw_boot = [&](const Limb& limb, BodyPart leg, BodyPart foot, bool left) {
                if (cond.is_amputated(leg) || cond.is_amputated(foot)) return;
                int end = hips_y + limb.length;
                int center = limb.at(limb.length);
                int height = std::min(limb.length + 1, (boots_style == 1 || boots_style == 4) ? 3 : 6);
                for (int y = end - height + 1; y < end; ++y)
                    garment_span(y, limb.at(y - hips_y), std::max(3, thigh_thick + 1), boot.base, boot.shadow);
                int foot_x = left ? center - thigh_thick / 2 - (cmd.direction == Direction::West ? 2 : 1) : center - thigh_thick / 2;
                item_layer.draw_span(end, foot_x, foot_x + thigh_thick + 1, boot.base, dark, dark);
                garment_span(end - height + 1, limb.at(limb.length - height + 1), std::max(3, thigh_thick + 1), boot.highlight, boot.shadow);
                if (boots_style == 3) item_layer.set_pixel(limb.at(limb.length - 2), end - 2, seam);
                if (boots_style == 4) item_layer.set_pixel(limb.at(limb.length - 1), end - 1, dark);
                if (boots_style == 5) {
                    for (int y = end - height + 2; y < end; y += 2)
                        garment_span(y, limb.at(y - hips_y), std::max(3, thigh_thick + 1), seam, boot.shadow);
                }
                if (boots_style == 6) {
                    item_layer.draw_hline(foot_x + 1, end - 1, thigh_thick, boot.highlight);
                    item_layer.set_pixel(limb.at(limb.length - 3), end - 3, seam);
                }
            };
            draw_boot(ll, BodyPart::LeftLeg, BodyPart::LeftFoot, true);
            draw_boot(rl, BodyPart::RightLeg, BodyPart::RightFoot, false);
        }
        composite_item();
    }

    // 6. PHYSICAL CONDITIONS OVERLAYS
    for (const auto& inj : cond.injuries) {
        if (!inj.active && !inj.healed) continue;

        // Skip injury if target body part is amputated
        if (cond.is_amputated(inj.body_part)) continue;

        int part_x = cx - shoulder_w / 2, part_y = torso_y, part_w = shoulder_w, part_h = torso_h;
        if (inj.body_part == BodyPart::Head) {
            part_x = head_x; part_y = head_y; part_w = head_w; part_h = head_h;
        }
        const Limb* limb = nullptr;
        switch (inj.body_part) {
            case BodyPart::LeftArm: case BodyPart::LeftHand: limb = &la; break;
            case BodyPart::RightArm: case BodyPart::RightHand: limb = &ra; break;
            case BodyPart::LeftLeg: case BodyPart::LeftFoot: limb = &ll; break;
            case BodyPart::RightLeg: case BodyPart::RightFoot: limb = &rl; break;
            default: break;
        }
        if (limb) {
            bool arm = limb == &la || limb == &ra;
            bool tip = inj.body_part == BodyPart::LeftHand || inj.body_part == BodyPart::RightHand ||
                       inj.body_part == BodyPart::LeftFoot || inj.body_part == BodyPart::RightFoot;
            part_x = arm ? 0 : -thigh_thick / 2;
            if (inj.body_part == BodyPart::LeftFoot) part_x -= dir_sign < 0 ? 2 : 1;
            part_y = limb->y + (tip ? limb->length : 0);
            part_w = (arm ? arm_base_thick : thigh_thick) + (tip ? (arm ? 1 : 2) : 0);
            part_h = tip ? (arm ? 2 : 1) : limb->length;
        }

        DeterministicRNG inj_rng(inj.visual_seed != 0 ? inj.visual_seed : static_cast<uint64_t>(inj.condition_id));
        int ox = part_x + inj_rng.range_int(0, std::max(0, part_w - 1));
        int oy = part_y + inj_rng.range_int(0, std::max(0, part_h - 1));

        if (limb) {
            int x = limb->at(oy - limb->y);
            part_x += x;
            ox += x;
        }
        ColorRGBA effect_col = {180, 25, 25, 240};
        if (inj.type == ConditionType::Bandage) effect_col = {235, 230, 220, 255};
        else if (inj.type == ConditionType::Scar) effect_col = {150, 110, 90, 220};
        else if (inj.type == ConditionType::Bruise) effect_col = {80, 50, 95, 200};

        buf.set_pixel(ox, oy, effect_col);
        if (inj.severity > 0.4f) {
            buf.set_pixel(ox + 1, oy, effect_col);
        }
        if (inj.type == ConditionType::Bandage) {
            for (int bx = 0; bx < part_w; ++bx) {
                buf.set_pixel(part_x + bx, oy, effect_col);
            }
        }
    }

    // Scale the whole composed sprite about the feet, including equipment and injuries.
    float growth = age_years < 5 ? 0.55f + 0.025f * (age_years - 1) :
                   age_years < 13 ? 0.65f + 0.025f * (age_years - 5) :
                   age_years < 18 ? 0.85f + 0.03f * (age_years - 13) : 1.0f;
    auto resize_person = [&](PixelBuffer& image) {
        if (growth >= 1.0f) return;
        PixelBuffer scaled(image.width, image.height, {0,0,0,0});
        int w = std::max(1, int(image.width * growth));
        int h = std::max(1, int(image.height * growth));
        int left = (image.width - w) / 2;
        int top = image.height - h - 1;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                scaled.set_pixel(left+x, top+y, image.get_pixel(x * image.width / w, y * image.height / h));
        image = std::move(scaled);
    };
    resize_person(buf);
    if (equipment_sprite) resize_person(*equipment_sprite);
    return buf;
}

} // namespace detail
} // namespace npc
