// SPDX-License-Identifier: MIT
#include <output/mixers.hpp>
#include <unity.h>

using namespace Espfc;
using Espfc::Output::Mixers;

// the airplane table is a straight port of betaflight 4.0 servoMixerAirplane:
// two flapperons on roll, rudder on yaw, elevator on pitch, throttle on thrust
void test_mixer_airplane_table()
{
    MixerConfig cfg = Mixers::getMixer(FC_MIXER_AIRPLANE, MixerConfig());
    TEST_ASSERT_EQUAL(5, cfg.count);
    TEST_ASSERT_NOT_NULL(cfg.mixes);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_THRUST, cfg.mixes[0].src);
    TEST_ASSERT_EQUAL(0, cfg.mixes[0].dst);
    TEST_ASSERT_EQUAL(100, cfg.mixes[0].rate);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_ROLL, cfg.mixes[1].src);
    TEST_ASSERT_EQUAL(1, cfg.mixes[1].dst);
    TEST_ASSERT_EQUAL(100, cfg.mixes[1].rate);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_ROLL, cfg.mixes[2].src);
    TEST_ASSERT_EQUAL(2, cfg.mixes[2].dst);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_YAW, cfg.mixes[3].src);
    TEST_ASSERT_EQUAL(3, cfg.mixes[3].dst);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_PITCH, cfg.mixes[4].src);
    TEST_ASSERT_EQUAL(4, cfg.mixes[4].dst);
}

// flying wing: elevon 1 = roll + pitch, elevon 2 = -roll + pitch, throttle last
void test_mixer_flying_wing_table()
{
    MixerConfig cfg = Mixers::getMixer(FC_MIXER_FLYING_WING, MixerConfig());
    TEST_ASSERT_EQUAL(3, cfg.count);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_THRUST, cfg.mixes[0].src);
    TEST_ASSERT_EQUAL(0, cfg.mixes[0].dst);
    TEST_ASSERT_EQUAL(100, cfg.mixes[0].rate);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_ROLL, cfg.mixes[1].src);
    TEST_ASSERT_EQUAL(1, cfg.mixes[1].dst);
    TEST_ASSERT_EQUAL(100, cfg.mixes[1].rate);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_PITCH, cfg.mixes[2].src);
    TEST_ASSERT_EQUAL(1, cfg.mixes[2].dst);
    TEST_ASSERT_EQUAL(100, cfg.mixes[2].rate);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_ROLL, cfg.mixes[3].src);
    TEST_ASSERT_EQUAL(2, cfg.mixes[3].dst);
    TEST_ASSERT_EQUAL(-100, cfg.mixes[3].rate);

    TEST_ASSERT_EQUAL(MIXER_SOURCE_PITCH, cfg.mixes[4].src);
    TEST_ASSERT_EQUAL(2, cfg.mixes[4].dst);
}

// FC_MIXER_AIRPLANE used to fall through to the empty mixer: a "supported" mode
// that silently wrote zero to every output
void test_mixer_airplane_is_not_empty()
{
    MixerConfig cfg = Mixers::getMixer(FC_MIXER_AIRPLANE, MixerConfig());
    TEST_ASSERT_GREATER_THAN(0, cfg.count);
    TEST_ASSERT_EQUAL(MIXER_SOURCE_NULL, cfg.mixes[cfg.count].src); // terminator present
}

void test_mixer_is_fixed_wing()
{
    TEST_ASSERT_TRUE(Mixers::isFixedWing(FC_MIXER_AIRPLANE));
    TEST_ASSERT_TRUE(Mixers::isFixedWing(FC_MIXER_FLYING_WING));
    TEST_ASSERT_TRUE(Mixers::isFixedWing(FC_MIXER_CUSTOM_AIRPLANE));
    TEST_ASSERT_FALSE(Mixers::isFixedWing(FC_MIXER_QUADX));
    TEST_ASSERT_FALSE(Mixers::isFixedWing(FC_MIXER_TRI));
    TEST_ASSERT_FALSE(Mixers::isFixedWing(FC_MIXER_CUSTOM));
}

// quad mixer must stay untouched by the wing work
void test_mixer_quad_unchanged()
{
    MixerConfig cfg = Mixers::getMixer(FC_MIXER_QUADX, MixerConfig());
    TEST_ASSERT_EQUAL(4, cfg.count);
}

// a gui-selected fixed wing must expose its control surfaces as servos even
// though the per-output motor/servo role stays at its quadx default
void test_mixer_surface_mask()
{
    // airplane: throttle on 0, surfaces on 1..4
    TEST_ASSERT_EQUAL_HEX32(0x1E, Mixers::surfaceMask(FC_MIXER_AIRPLANE));
    // flying wing: throttle on 0, elevons on 1..2
    TEST_ASSERT_EQUAL_HEX32(0x06, Mixers::surfaceMask(FC_MIXER_FLYING_WING));
    // anything else drives motors, no surfaces
    TEST_ASSERT_EQUAL_HEX32(0x00, Mixers::surfaceMask(FC_MIXER_QUADX));
    TEST_ASSERT_EQUAL_HEX32(0x00, Mixers::surfaceMask(FC_MIXER_TRI));
}

// custom airplane mixers must expose only the channels their own rules drive,
// and never the thrust channel
void test_mixer_surface_mask_custom_airplane()
{
    MixerEntry entries[] = {
        {MIXER_SOURCE_THRUST, 0, 100},
        {MIXER_SOURCE_ROLL, 1, 100},
        {MIXER_SOURCE_PITCH, 4, 100},
        {MIXER_SOURCE_YAW, 2, 100},
        {},
    };
    MixerConfig custom(4, entries);
    TEST_ASSERT_EQUAL_HEX32(0x16, Mixers::surfaceMask(FC_MIXER_CUSTOM_AIRPLANE, custom));
    TEST_ASSERT_EQUAL_HEX32(0x00, Mixers::surfaceMask(FC_MIXER_CUSTOM_AIRPLANE));
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_mixer_airplane_table);
    RUN_TEST(test_mixer_flying_wing_table);
    RUN_TEST(test_mixer_airplane_is_not_empty);
    RUN_TEST(test_mixer_is_fixed_wing);
    RUN_TEST(test_mixer_quad_unchanged);
    RUN_TEST(test_mixer_surface_mask);
    RUN_TEST(test_mixer_surface_mask_custom_airplane);
    return UNITY_END();
}
