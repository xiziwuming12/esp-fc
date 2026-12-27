// SPDX-License-Identifier: MIT
#include "debug_espfc.hpp"
#include "stream/null_writable.hpp"
#include <utility>

namespace Espfc {

static Stream::NullWritable _nullWriter;
Stream::Printer _debugStream{_nullWriter};

void initDebugStream(Stream::Printer p)
{
    _debugStream = std::move(p);
}

} // namespace Espfc
