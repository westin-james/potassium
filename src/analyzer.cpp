#include "dep_audit/analyzer.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>

namespace dep_audit {
namespace {

constexpr std::string_view kSourceExtensions[] = {
    ".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx"
};

bool is_source_file(const std::filesystem::path& path) {
    const auto ext = path.extension().string();
    return std::ranges::find(kSourceExtensions, ext) != std::end(kSourceExtensions);
}

std::string normalize_path_string(const std::filesystem::path& path) {
    return path.generic_string();
}

bool is_ignored_path(const std::filesystem::path& path, const std::vector<std::string>& ignored_paths) {
    const auto generic = normalize_path_string(path);
    return std::ranges::any_of(ignored_paths, [&](const std::string& ignored) {
        return !ignored.empty() && generic.find(ignored) != std::string::npos;
    });
}

std::string dependency_name_from_include(const std::string& include_name) {
    const auto slash = include_name.find('/');
    if (slash == std::string::npos) {
        return include_name;
    }
    return include_name.substr(0, slash);
}

std::string lower_copy(std::string value) {
    std::ranges::transform(value, value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

bool headers_include_fragment(const std::set<std::string>& headers, std::initializer_list<std::string_view> fragments) {
    for (const auto& header : headers) {
        for (const auto fragment : fragments) {
            if (header.find(fragment) != std::string::npos) {
                return true;
            }
        }
    }
    return false;
}

struct DependencyNarrative {
    ReplacementPotential potential {ReplacementPotential::Unknown};
    std::string assessment;
    std::string confidence;
    std::vector<std::string> reasons;
    std::string caution;
};

DependencyNarrative infer_narrative(const DependencyUsage& usage) {
    static const std::unordered_set<std::string> low_replacement = {
        "openssl", "curl", "libcurl", "sqlite", "sqlite3", "zlib", "protobuf", "grpc"
    };
    static const std::unordered_set<std::string> known_large_dependencies = {
        "boost", "qt", "wx", "grpc", "protobuf", "opencv", "poco"
    };

    const auto lowered = lower_copy(usage.dependency_name);
    DependencyNarrative narrative;

    if (low_replacement.contains(lowered)) {
        narrative.potential = ReplacementPotential::Low;
        narrative.assessment = "Low-suspicion candidate";
        narrative.confidence = "High";
        narrative.reasons = {
            "Dependency looks security-sensitive, protocol-heavy, or behavior-rich.",
            "Replacing it would need careful review beyond include surface alone."
        };
        narrative.caution = "Potassium has not verified behavior equivalence. Prefer auditing usage before considering replacement.";
        return narrative;
    }

    if (usage.files.size() <= 2 && usage.include_count <= 2) {
        narrative.potential = ReplacementPotential::High;
        narrative.assessment = "High-suspicion candidate";
        narrative.confidence = known_large_dependencies.contains(lowered) ? "High" : "Medium";
    } else if (usage.files.size() <= 4) {
        narrative.potential = ReplacementPotential::Medium;
        narrative.assessment = "Medium-suspicion candidate";
        narrative.confidence = "Medium";
    } else {
        narrative.potential = ReplacementPotential::Unknown;
        narrative.assessment = "Review candidate";
        narrative.confidence = "Low";
    }

    if (usage.files.size() == 1) {
        narrative.reasons.push_back("Used in only 1 file.");
    } else if (usage.files.size() == 2) {
        narrative.reasons.push_back("Used in only 2 files.");
    } else if (usage.files.size() <= 4) {
        narrative.reasons.push_back("Usage surface is still limited to a small number of files.");
    } else {
        narrative.reasons.push_back("Include surface spans several files, so the signal is weaker.");
    }

    if (usage.include_count == 1) {
        narrative.reasons.push_back("Only 1 external include was detected.");
    } else if (usage.include_count <= 3) {
        narrative.reasons.push_back("Only a small number of external includes were detected.");
    }

    if (known_large_dependencies.contains(lowered)) {
        narrative.reasons.push_back("Header belongs to a known large dependency.");
    }

    if (lowered == "boost" && headers_include_fragment(usage.headers, {"algorithm/string"})) {
        narrative.reasons.push_back("Usage appears string-helper related.");
    } else if ((lowered == "fmt" && headers_include_fragment(usage.headers, {"fmt/core.h", "fmt/format.h"})) ||
               headers_include_fragment(usage.headers, {"string", "format"})) {
        narrative.reasons.push_back("Headers suggest utility-style usage that may have standard-library alternatives.");
    }

    narrative.caution = "Potassium has not verified behavior equivalence. Add tests before replacing dependency code.";
    return narrative;
}

std::filesystem::path make_relative_or_original(const std::filesystem::path& root, const std::filesystem::path& file) {
    std::error_code ec;
    const auto relative = std::filesystem::relative(file, root, ec);
    if (ec || relative.empty()) {
        return file;
    }
    return relative;
}

}  // namespace

ScanResult Analyzer::scan(const ScanOptions& options) const {
    ScanResult result;

    std::unordered_map<std::string, DependencyUsage> dependency_map;
    std::unordered_map<std::string, StandardHeaderUsage> standard_header_map;

    if (!std::filesystem::exists(options.root)) {
        return result;
    }

    std::error_code iterator_error;
    std::filesystem::recursive_directory_iterator it(
        options.root,
        std::filesystem::directory_options::skip_permission_denied,
        iterator_error);
    std::filesystem::recursive_directory_iterator end;

    for (; it != end; it.increment(iterator_error)) {
        if (iterator_error) {
            iterator_error.clear();
            continue;
        }

        const auto& entry = *it;
        const auto path = entry.path();

        if (is_ignored_path(path, options.ignored_paths)) {
            if (entry.is_directory()) {
                it.disable_recursion_pending();
            }
            continue;
        }

        if (!entry.is_regular_file() || !is_source_file(path)) {
            continue;
        }

        ++result.scanned_file_count;

        std::ifstream input(path);
        if (!input) {
            continue;
        }

        std::string line;
        std::size_t line_number = 0;
        while (std::getline(input, line)) {
            ++line_number;
            const auto parsed = parse_include_line(line, path, line_number);
            if (!parsed.has_value()) {
                continue;
            }

            auto include = parsed.value();
            include.file = make_relative_or_original(options.root, include.file);

            if (include.kind == IncludeKind::Local) {
                result.local_includes.push_back(std::move(include));
                continue;
            }

            if (include.include_name.find('/') == std::string::npos) {
                auto& header_usage = standard_header_map[include.include_name];
                header_usage.header_name = include.include_name;
                header_usage.files.insert(include.file);
                ++header_usage.include_count;
                continue;
            }

            const auto dependency_name = dependency_name_from_include(include.include_name);
            auto& usage = dependency_map[dependency_name];
            usage.dependency_name = dependency_name;
            usage.headers.insert(include.include_name);
            usage.files.insert(include.file);
            ++usage.include_count;
        }
    }

    result.dependencies.reserve(dependency_map.size());
    for (auto& [name, usage] : dependency_map) {
        const auto narrative = infer_narrative(usage);
        usage.potential = narrative.potential;
        usage.assessment = narrative.assessment;
        usage.confidence = narrative.confidence;
        usage.reasons = narrative.reasons;
        usage.caution = narrative.caution;
        result.dependencies.push_back(std::move(usage));
    }

    result.standard_headers.reserve(standard_header_map.size());
    for (auto& [name, usage] : standard_header_map) {
        result.standard_headers.push_back(std::move(usage));
    }

    std::ranges::sort(result.dependencies, [](const DependencyUsage& lhs, const DependencyUsage& rhs) {
        if (lhs.include_count != rhs.include_count) {
            return lhs.include_count < rhs.include_count;
        }
        return lhs.dependency_name < rhs.dependency_name;
    });

    std::ranges::sort(result.standard_headers, [](const StandardHeaderUsage& lhs, const StandardHeaderUsage& rhs) {
        if (lhs.files.size() != rhs.files.size()) {
            return lhs.files.size() > rhs.files.size();
        }
        return lhs.header_name < rhs.header_name;
    });

    if (options.top > 0 && result.dependencies.size() > options.top) {
        result.dependencies.resize(options.top);
    }

    return result;
}

}  // namespace dep_audit
