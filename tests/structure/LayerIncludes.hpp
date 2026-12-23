// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace superjx::tests
{

/// Includes of a source text that its layer must not have.
[[nodiscard]] std::vector<std::string> forbiddenIncludes(std::string_view layer, const std::string& text);

} // namespace superjx::tests
