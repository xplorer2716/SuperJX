// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace superjx::tests
{

/// Raw visual values of a source text, by the patterns of section 8 of FTR-DSN-001 (RQ-DSN-010).
/// Each report is "path:line: offending text". Comments and text literals are not read.
[[nodiscard]] std::vector<std::string> rawVisualValues(std::string_view path, std::string_view text);

} // namespace superjx::tests
