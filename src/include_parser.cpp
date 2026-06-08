#include "dep_audit/include_parser.hpp"

#include <regex>

namespace dep_audit {

std::optional<IncludeDirective> parse_include_line(
    const std::string& line,
    const std::filesystem::path& file,
    std::size_t line_number) {
    static const std::regex include_regex(
        R"(^\s*#\s*include\s*([<"])([^>"]+)[>"]\s*(?:(?://.*)|(?:/\*.*\*/))?\s*$)");

    std::smatch match;
    if (!std::regex_match(line, match, include_regex)) {
        return std::nullopt;
    }

    IncludeDirective include;
    include.include_name = match[2].str();
    include.file = file;
    include.line_number = line_number;
    include.kind = match[1].str() == "<" ? IncludeKind::System : IncludeKind::Local;
    return include;
}

}  // namespace dep_audit
