// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/Protocol.hpp"

namespace superjx::jx10
{

// RQ-PRM-005, RQ-SYX-008
bool isDataValue(int value) noexcept
{
    return value >= 0 && value <= maxDataValue;
}

} // namespace superjx::jx10
