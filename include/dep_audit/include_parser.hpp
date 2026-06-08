#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace dep_audit {

enum class IncludeKind {
    System,
    Local
};

struct IncludeDirective {
    std::string include_name;
    std::filesystem::path file;
    std::size_t line_number {};
    IncludeKind kind {IncludeKind::System};
};

std::optional<IncludeDirective> parse_include_line(
    const std::string& line,
    const std::filesystem::path& file,
    std::size_t line_number);

}  // namespace dep_audit

