// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string_view>

namespace superjx::plugin
{

/// Inventory of the third-party components of this build, in SPDX JSON.
[[nodiscard]] std::string_view inventoryText() noexcept;

} // namespace superjx::plugin
