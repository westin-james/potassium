#pragma once

#include "dep_audit/include_parser.hpp"

#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace dep_audit {

enum class ReplacementPotential {
    Low,
    Medium,
    High,
    Unknown
};

struct DependencyUsage {
    std::string dependency_name;
    std::set<std::string> headers;
    std::set<std::filesystem::path> files;
    int include_count {};
    ReplacementPotential potential {ReplacementPotential::Unknown};
    std::string assessment;
    std::string confidence;
    std::vector<std::string> reasons;
    std::string caution;
};

struct StandardHeaderUsage {
    std::string header_name;
    std::set<std::filesystem::path> files;
    int include_count {};
};

struct ScanOptions {
    std::filesystem::path root;
    std::vector<std::string> ignored_paths;
    bool show_files {false};
    bool json {false};
    std::size_t top {0};
};

struct ScanResult {
    std::vector<IncludeDirective> local_includes;
    std::vector<DependencyUsage> dependencies;
    std::vector<StandardHeaderUsage> standard_headers;
    std::size_t scanned_file_count {};
};

class Analyzer {
public:
    [[nodiscard]] ScanResult scan(const ScanOptions& options) const;
};

}  // namespace dep_audit
