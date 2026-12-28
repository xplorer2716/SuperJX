// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <map>
#include <string>

namespace superjx::tests
{

/// Names and tags of the dependencies that a CMake file downloads, given there or in a variable of the same file.
[[nodiscard]] std::map<std::string, std::string> downloadedDependencies(const std::string& cmake);

/// Names and revisions of the files of other projects that a CMake file declares as kept in the repository.
[[nodiscard]] std::map<std::string, std::string> vendoredDependencies(const std::string& cmake);

/// Names and versions of the first two columns of the Markdown tables of a dependency list.
[[nodiscard]] std::map<std::string, std::string> listedDependencies(const std::string& markdown);

/// Names and licences of the same tables, without what is written after the licence in brackets.
[[nodiscard]] std::map<std::string, std::string> listedLicences(const std::string& markdown);

} // namespace superjx::tests
