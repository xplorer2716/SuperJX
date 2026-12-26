// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <vector>

namespace superjx::plugin
{

/// Newest value of each parameter that the host has changed. Any thread can write, without a wait nor an allocation; one
/// thread at a time reads.
class HostMailbox final
{
public:
    explicit HostMailbox(std::size_t parameterCount);

    /// Replaces the value of a parameter.
    void put(std::size_t parameter, int value) noexcept;

    /// Takes the newest value of a parameter, or nothing if it has not changed since the last call.
    [[nodiscard]] std::optional<int> take(std::size_t parameter) noexcept;

private:
    struct Entry
    {
        std::atomic<int> value{0};
        std::atomic<bool> isChanged{false};
    };
    static_assert(std::atomic<int>::is_always_lock_free && std::atomic<bool>::is_always_lock_free);

    std::vector<Entry> entries;
};

} // namespace superjx::plugin
