// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"
#include "utils/filter.hpp"
#include <madgwick.hpp>
#include <mahony.hpp>
#include <rtqf.hpp>

namespace Espfc::Control {

class Fusion
{
public:
    Fusion(Model &model);
    int begin();
    int reload(ModelChangeEvent event);
    int update();
    void restoreGain();

private:
    Quaternion madgwickFusion(VectorFloat g, VectorFloat a, VectorFloat m);
    Quaternion mahonyFusion(VectorFloat g, VectorFloat a, VectorFloat m);
    Quaternion rtqfFusion(VectorFloat g, VectorFloat a, VectorFloat m);
    Quaternion filterQuaternion(const Quaternion &q);

    Model &_model;
    Madgwick _madgwick;
    Mahony _mahony;
    Rtqf _rtqf;
    Utils::Filter _qFilter[4];
    bool _useMag;
};

} // namespace Espfc::Control
