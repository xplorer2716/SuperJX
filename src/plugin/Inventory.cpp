// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/Inventory.hpp"

#include "InventoryData.h"

namespace superjx::plugin
{

// RQ-BLD-011, DEC-BLD-010
std::string_view inventoryText() noexcept
{
    return {superjx_inventorydata::superjx_spdx_json, static_cast<std::size_t>(superjx_inventorydata::superjx_spdx_jsonSize)};
}

} // namespace superjx::plugin
