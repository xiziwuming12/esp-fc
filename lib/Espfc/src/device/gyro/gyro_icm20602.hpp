// SPDX-License-Identifier: MIT
#pragma once

#include "gyro_mpu6050.hpp"

namespace Espfc::Device::Gyro {

class GyroICM20602 : public GyroMPU6050
{
public:
    GyroDeviceType getType() const override;

    bool hasAuxI2C() const override
    {
        return false;
    }

    void setDLPFMode(uint8_t mode) override;

    bool testConnection() override;
};

} // namespace Espfc::Device::Gyro
