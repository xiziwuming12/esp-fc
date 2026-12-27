// SPDX-License-Identifier: MIT
#pragma once

#include <cstring>
#include <hal/board.hpp>
#include <unity.h>

namespace TestUtil {

inline int abortCount = 0;

inline void abortHandler(const char *)
{
    abortCount++;
    TEST_ABORT();
}

template<typename Fn>
bool aborts(Fn fn)
{
    jmp_buf saved;
    std::memcpy(&saved, &Unity.AbortFrame, sizeof(saved));
    Hal::setAbortHandler(abortHandler);
    const int before = abortCount;
    if (TEST_PROTECT()) {
        fn();
    }
    Hal::setAbortHandler(nullptr);
    std::memcpy(&Unity.AbortFrame, &saved, sizeof(saved));
    return abortCount > before;
}

} // namespace TestUtil
