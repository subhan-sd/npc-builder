#include "npc/generator.hpp"
#include "test_framework.hpp"
#include <iostream>

int main() {
    auto profile = npc::CharacterGenerator::generate_profile_from_seed(12345, 1);
    npc::AnimationCommand cmd{};
    npc::EquipmentLoadout empty;
    auto original = npc::CharacterGenerator::render_profile(profile, cmd);
    auto unchanged = npc::CharacterGenerator::render_equipped(profile, cmd, empty);
    TEST_ASSERT(original.pixels == unchanged.pixels);

    for (auto item : {npc::EquipmentLoadout{true, false, false, false},
                      npc::EquipmentLoadout{false, true, false, false},
                      npc::EquipmentLoadout{false, false, true, false},
                      npc::EquipmentLoadout{false, false, false, true}}) {
        TEST_ASSERT(original.pixels != npc::CharacterGenerator::render_equipped(profile, cmd, item).pixels);
    }

    for (int direction = 0; direction < 4; ++direction) {
        for (int state = 0; state < 6; ++state) {
            cmd.direction = static_cast<npc::Direction>(direction);
            cmd.state = static_cast<npc::AnimationState>(state);
            cmd.anim_time = 0.25f;
            auto bare = npc::CharacterGenerator::render_profile(profile, cmd);
            npc::EquipmentLoadout dressed{true, true, true, true};
            auto clothed = npc::CharacterGenerator::render_equipped(profile, cmd, dressed);
            TEST_ASSERT(bare.pixels != clothed.pixels);
            auto repeated = npc::CharacterGenerator::render_equipped(profile, cmd, dressed);
            TEST_ASSERT(clothed.pixels == repeated.pixels);
        }
    }
    // Independently exported item sprites must composite to the same image
    // as the equipped renderer for every direction, including animated poses.
    for (int direction = 0; direction < 4; ++direction) {
        cmd = {npc::AnimationState::Walk, static_cast<npc::Direction>(direction), 0.25f, 1.0f};
        auto composite = npc::CharacterGenerator::render_profile(profile, cmd);
        npc::EquipmentLoadout all{3, 2, 3, 2};
        for (auto item : {npc::EquipmentLoadout{3, 0, 0, 0},
                          npc::EquipmentLoadout{0, 2, 0, 0},
                          npc::EquipmentLoadout{0, 0, 3, 0},
                          npc::EquipmentLoadout{0, 0, 0, 2}}) {
            auto asset = npc::CharacterGenerator::render_equipment_sprite(profile, cmd, item);
            TEST_ASSERT(asset.width == 32 && asset.height == 48);
            bool opaque = false, transparent = false;
            for (int y = 0; y < asset.height; ++y) {
                for (int x = 0; x < asset.width; ++x) {
                    auto px = asset.get_pixel(x, y);
                    opaque |= px.a > 0;
                    transparent |= px.a == 0;
                    composite.set_pixel(x, y, px);
                }
            }
            TEST_ASSERT(opaque && transparent);
        }
        auto equipped = npc::CharacterGenerator::render_equipped(profile, cmd, all);
        TEST_ASSERT(composite.pixels == equipped.pixels);
    }
    cmd = {};
    npc::EquipmentLoadout shirt{true, false, false, false};
    npc::EquipmentLoadout armor{false, false, true, false};
    npc::EquipmentLoadout both{true, false, true, false};
    auto shirt_img = npc::CharacterGenerator::render_equipped(profile, cmd, shirt);
    auto armor_img = npc::CharacterGenerator::render_equipped(profile, cmd, armor);
    auto both_img = npc::CharacterGenerator::render_equipped(profile, cmd, both);
    TEST_ASSERT(shirt_img.pixels != both_img.pixels);
    TEST_ASSERT(armor_img.pixels != both_img.pixels);
    profile.physical.conditions.set_amputated(npc::BodyPart::LeftLeg, true);
    auto amputated = npc::CharacterGenerator::render_profile(profile, cmd);
    auto dressed = npc::CharacterGenerator::render_equipped(profile, cmd, {true, true, true, true});
    TEST_ASSERT(amputated.pixels != dressed.pixels);
    for (int slot = 0; slot < 4; ++slot) {
        std::vector<npc::PixelBuffer> variants;
        for (int style = 1; style <= 6; ++style) {
            npc::EquipmentLoadout item;
            if (slot == 0) item.shirt = style;
            if (slot == 1) item.pants = style;
            if (slot == 2) item.armor = style;
            if (slot == 3) item.boots = style;
            variants.push_back(npc::CharacterGenerator::render_equipped(profile, cmd, item));
        }
        for (size_t i = 0; i < variants.size(); ++i)
            for (size_t j = i + 1; j < variants.size(); ++j)
                TEST_ASSERT(variants[i].pixels != variants[j].pixels);
    }
    return npc::test::failure_count() ? 1 : 0;
}
