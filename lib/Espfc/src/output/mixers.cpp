// SPDX-License-Identifier: MIT
#include "output/mixers.hpp"

namespace Espfc::Output {

MixerConfig Mixers::getMixer(MixerType mixer, const MixerConfig &custom)
{
    // clang-format off
  // default empty mixer
  static MixerEntry mixesEmpty[] = {
    {} // terminator
  };

  // quadX mixer
  static MixerEntry mixesQuadX[] = {
    // RR                              FR                              RL                              FL
    {MIXER_SOURCE_ROLL,   0, -100}, {MIXER_SOURCE_ROLL,   1, -100}, {MIXER_SOURCE_ROLL,   2,  100}, {MIXER_SOURCE_ROLL,   3,  100},
    {MIXER_SOURCE_PITCH,  0,  100}, {MIXER_SOURCE_PITCH,  1, -100}, {MIXER_SOURCE_PITCH,  2,  100}, {MIXER_SOURCE_PITCH,  3, -100},
    {MIXER_SOURCE_YAW,    0, -100}, {MIXER_SOURCE_YAW,    1,  100}, {MIXER_SOURCE_YAW,    2,  100}, {MIXER_SOURCE_YAW,    3, -100},
    {MIXER_SOURCE_THRUST, 0,  100}, {MIXER_SOURCE_THRUST, 1,  100}, {MIXER_SOURCE_THRUST, 2,  100}, {MIXER_SOURCE_THRUST, 3,  100},
    {} // terminator
  };

  // quadX mixer
  static MixerEntry mixesQuadX1234[] = {
    // FL                              FR                              RR                              RL
    {MIXER_SOURCE_ROLL,   0,  100}, {MIXER_SOURCE_ROLL,   1, -100}, {MIXER_SOURCE_ROLL,   2, -100}, {MIXER_SOURCE_ROLL,   3,  100},
    {MIXER_SOURCE_PITCH,  0, -100}, {MIXER_SOURCE_PITCH,  1, -100}, {MIXER_SOURCE_PITCH,  2,  100}, {MIXER_SOURCE_PITCH,  3,  100},
    {MIXER_SOURCE_YAW,    0, -100}, {MIXER_SOURCE_YAW,    1,  100}, {MIXER_SOURCE_YAW,    2, -100}, {MIXER_SOURCE_YAW,    3,  100},
    {MIXER_SOURCE_THRUST, 0,  100}, {MIXER_SOURCE_THRUST, 1,  100}, {MIXER_SOURCE_THRUST, 2,  100}, {MIXER_SOURCE_THRUST, 3,  100},
    {} // terminator
  };

  // tricopter mixer
  static MixerEntry mixesTricopter[] = {
    // FL                              FR                              RMotor                          RServo
    {MIXER_SOURCE_ROLL,   0,    0}, {MIXER_SOURCE_ROLL,   1, -100}, {MIXER_SOURCE_ROLL,   2,  100}, {MIXER_SOURCE_ROLL,   3,    0},
    {MIXER_SOURCE_PITCH,  0,  133}, {MIXER_SOURCE_PITCH,  1,  -67}, {MIXER_SOURCE_PITCH,  2,  -67}, {MIXER_SOURCE_PITCH,  3,    0},
    {MIXER_SOURCE_YAW,    0,    0}, {MIXER_SOURCE_YAW,    1,    0}, {MIXER_SOURCE_YAW,    2,    0}, {MIXER_SOURCE_YAW,    3,  100},
    {MIXER_SOURCE_THRUST, 0,  100}, {MIXER_SOURCE_THRUST, 1,  100}, {MIXER_SOURCE_THRUST, 2,  100}, {MIXER_SOURCE_THRUST, 3,    0},
    {} // terminator
  };

  // tricopter mixer
  static MixerEntry mixesGimbal[] = {
    // L                               R
    {MIXER_SOURCE_PITCH,  0,  100}, {MIXER_SOURCE_PITCH,  1,   100},
    {MIXER_SOURCE_YAW,    0,  100}, {MIXER_SOURCE_YAW,    1,  -100},
    {} // terminator
  };

  // fixed wing, ported from betaflight 4.0 flight/servos.c servoMixerAirplane / servoMixerFlyingWing
  // throttle sits on channel 0 so the motor keeps rmt channel 0, the control
  // surfaces follow on ledc: 0 throttle, 1 flapperon_1, 2 flapperon_2, 3 rudder, 4 elevator
  static MixerEntry mixesAirplane[] = {
    {MIXER_SOURCE_THRUST, 0,  100},
    {MIXER_SOURCE_ROLL,   1,  100},
    {MIXER_SOURCE_ROLL,   2,  100},
    {MIXER_SOURCE_YAW,    3,  100},
    {MIXER_SOURCE_PITCH,  4,  100},
    {} // terminator
  };

  // flying wing / delta: two elevon servos, each takes roll + pitch, roll of the
  // second one negated (betaflight: flapperon_2 = -roll + pitch)
  // 0 throttle, 1 elevon_1, 2 elevon_2
  static MixerEntry mixesFlyingWing[] = {
    {MIXER_SOURCE_THRUST, 0,  100},
    {MIXER_SOURCE_ROLL,   1,  100},
    {MIXER_SOURCE_PITCH,  1,  100},
    {MIXER_SOURCE_ROLL,   2, -100},
    {MIXER_SOURCE_PITCH,  2,  100},
    {} // terminator
  };
    // clang-format on
    switch (mixer) {
    case FC_MIXER_QUADX:
        return {4, mixesQuadX};

    case FC_MIXER_QUADX_1234:
        return {4, mixesQuadX1234};

    case FC_MIXER_TRI:
        return {4, mixesTricopter};

    case FC_MIXER_GIMBAL:
        return {2, mixesGimbal};

    case FC_MIXER_AIRPLANE:
        return {5, mixesAirplane};

    case FC_MIXER_FLYING_WING:
        return {3, mixesFlyingWing};

    case FC_MIXER_CUSTOM:
    case FC_MIXER_CUSTOM_TRI:
    case FC_MIXER_CUSTOM_AIRPLANE:
        return custom;

    default:
        return {0, mixesEmpty};
    }
    return {0, mixesEmpty};
}

bool Mixers::isFixedWing(MixerType mixer)
{
    return mixer == FC_MIXER_AIRPLANE || mixer == FC_MIXER_FLYING_WING || mixer == FC_MIXER_CUSTOM_AIRPLANE;
}

uint32_t Mixers::surfaceMask(MixerType mixer, const MixerConfig &custom)
{
    if (!isFixedWing(mixer)) {
        return 0;
    }
    const MixerConfig cfg = getMixer(mixer, custom);
    uint32_t mask = 0;
    for (const MixerEntry *e = cfg.mixes; e && e->src != MIXER_SOURCE_NULL; e++) {
        if (e->src == MIXER_SOURCE_THRUST || e->dst >= 32) {
            continue;
        }
        mask |= 1u << e->dst;
    }
    return mask;
}

} // namespace Espfc::Output
