// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"

namespace Espfc::Connect {

// Browser based firmware update: an AP + a tiny web page served straight from
// flash, and esp_ota writes into the inactive app slot. Enabled only on the
// ESPFC_OTA build, which uses the dual app partition table.
class OtaServer
{
public:
    // bring up the AP and the http server, called from the `ota` CLI command
    static int start();
    // pump http requests and handle the deferred reboot, cheap when idle
    static int update();
    static bool isActive();
    // hex token required by the upload endpoints, 32 chars + nul
    static void authToken(char *out, size_t len);
};

} // namespace Espfc::Connect
