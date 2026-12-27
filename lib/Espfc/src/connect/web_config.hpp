// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"

namespace Espfc::Connect {

// Browser configurator: the page is served straight from flash and every tab talks
// to the normal MspProcessor over http, so nothing protocol wise is duplicated.
// POST /msp carries one msp frame as hex and returns the reply frame as hex, which
// keeps the body binary safe without a custom content type.
class WebConfig
{
public:
    // bring up the AP and the http server, called from the `web` CLI command
    static int start(Model &model);
    // pump http requests, cheap when idle
    static int update();
    static bool isActive();
};

} // namespace Espfc::Connect
