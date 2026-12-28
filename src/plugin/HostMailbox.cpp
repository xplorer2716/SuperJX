// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/HostMailbox.hpp"

namespace superjx::plugin
{

// RQ-DAW-014, DEC-DAW-005
HostMailbox::HostMailbox(std::size_t parameterCount) : entries(parameterCount) {}

// RQ-DAW-014, DEC-DAW-005: the value comes before its flag, so that a flag that is seen has its value
void HostMailbox::put(std::size_t parameter, int value) noexcept
{
    auto& entry = entries[parameter];
    entry.value.store(value, std::memory_order_relaxed);
    entry.isChanged.store(true, std::memory_order_release);
}

// RQ-DAW-014, DEC-DAW-005: the flag is lowered first, so that a value written meanwhile is taken next time
std::optional<int> HostMailbox::take(std::size_t parameter) noexcept
{
    auto& entry = entries[parameter];
    if (!entry.isChanged.exchange(false, std::memory_order_acquire))
        return std::nullopt;
    return entry.value.load(std::memory_order_relaxed);
}

} // namespace superjx::plugin
