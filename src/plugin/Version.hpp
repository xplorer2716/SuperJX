// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace superjx::plugin
{

/// Version of this build with its stage, such as "2026.12.28-1740-preprod". The version given to the host has numbers only.
[[nodiscard]] const char* fullVersion() noexcept;

} // namespace superjx::plugin
