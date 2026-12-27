// SPDX-License-Identifier: MIT
#pragma once

// The one place the released version string lives. It used to be repeated as
// -DESPFC_VERSION=v6.0-allinone-beta5 in nine platformio.ini sections, and a
// build flag feeds the scons signature, so bumping it forced a full rebuild of
// every object in the tree. As a header it only rebuilds the units that include
// it (platform.c and OtaServer.cpp) plus the link step.
//
// The token stays unquoted so STR()/ESPFC_VERSION_STR() can stringify it, which
// is what platform.c and the ota page do.

#ifndef ESPFC_VERSION
#ifdef ESPFC_BT
#define ESPFC_VERSION v6.0 - allinone - beta5 - bt
#else
#define ESPFC_VERSION v6.0 - allinone - beta5
#endif
#endif
