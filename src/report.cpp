#include "dep_audit/report.hpp"

#include <sstream>
#include <string_view>

namespace dep_audit {
namespace {

std::string suspicion_heading(ReplacementPotential potential) {
    switch (potential) {
        case ReplacementPotential::High:
            return "High-suspicion dependencies";
        case ReplacementPotential::Medium:
            return "Medium-suspicion dependencies";
        case ReplacementPotential::Low:
            return "Low-suspicion dependencies";
        case ReplacementPotential::Unknown:
            return "Review candidates";
    }
    return "Review candidates";
}

std::string escape_json(std::string_view input) {
    std::string escaped;
    escaped.reserve(input.size());
    for (const char ch : input) {
        switch (ch) {
            case '\\':
                escaped += "\\\\";
                break;
            case '"':
                escaped += "\\\"";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                escaped += ch;
                break;
        }
    }
    return escaped;
}

}  // namespace

std::string render_text_report(const ScanResult& result, const ScanOptions& options) {
    std::ostringstream out;
    out << "Potassium Dependency Surface Report\n";
    out << "===================================\n\n";
    out << "Scanned files: " << result.scanned_file_count << "\n\n";

    if (result.dependencies.empty()) {
        out << "No external-looking dependencies found.\n";
    } else {
        for (const auto potential : {
                 ReplacementPotential::High,
                 ReplacementPotential::Medium,
                 ReplacementPotential::Low,
                 ReplacementPotential::Unknown}) {
            bool printed_heading = false;
            for (const auto& dependency : result.dependencies) {
                if (dependency.potential != potential) {
                    continue;
                }

                if (!printed_heading) {
                    out << suspicion_heading(potential) << ":\n\n";
                    printed_heading = true;
                }

                out << dependency.dependency_name << "\n";
                out << "  Headers:\n";
                for (const auto& header : dependency.headers) {
                    out << "    " << header << "\n";
                }

                if (options.show_files) {
                    out << "  Used in:\n";
                    for (const auto& file : dependency.files) {
                        out << "    " << file.generic_string() << "\n";
                    }
                }

                out << "  Assessment:\n";
                out << "    " << dependency.assessment << "\n";
                out << "  Confidence:\n";
                out << "    " << dependency.confidence << "\n";
                out << "  Why flagged:\n";
                for (const auto& reason : dependency.reasons) {
                    out << "    " << reason << "\n";
                }
                out << "  Caution:\n";
                out << "    " << dependency.caution << "\n\n";
            }
        }
    }

    if (!result.standard_headers.empty()) {
        out << "Standard library headers:\n";
        for (const auto& header : result.standard_headers) {
            out << "  " << header.header_name << ": " << header.files.size() << " file";
            if (header.files.size() != 1) {
                out << "s";
            }
            out << "\n";
        }
    }

    return out.str();
}

std::string render_json_report(const ScanResult& result, const ScanOptions&) {
    std::ostringstream out;
    out << "{\n";
    out << "  \"tool\": \"potassium\",\n";
    out << "  \"scanned_file_count\": " << result.scanned_file_count << ",\n";
    out << "  \"dependencies\": [\n";

    for (std::size_t index = 0; index < result.dependencies.size(); ++index) {
        const auto& dependency = result.dependencies[index];
        out << "    {\n";
        out << "      \"name\": \"" << escape_json(dependency.dependency_name) << "\",\n";

        out << "      \"headers\": [";
        bool first_header = true;
        for (const auto& header : dependency.headers) {
            if (!first_header) {
                out << ", ";
            }
            out << "\"" << escape_json(header) << "\"";
            first_header = false;
        }
        out << "],\n";

        out << "      \"files\": [";
        bool first_file = true;
        for (const auto& file : dependency.files) {
            if (!first_file) {
                out << ", ";
            }
            out << "\"" << escape_json(file.generic_string()) << "\"";
            first_file = false;
        }
        out << "],\n";

        out << "      \"include_count\": " << dependency.include_count << ",\n";
        out << "      \"assessment\": \"" << escape_json(dependency.assessment) << "\",\n";
        out << "      \"confidence\": \"" << escape_json(dependency.confidence) << "\",\n";
        out << "      \"reasons\": [";
        bool first_reason = true;
        for (const auto& reason : dependency.reasons) {
            if (!first_reason) {
                out << ", ";
            }
            out << "\"" << escape_json(reason) << "\"";
            first_reason = false;
        }
        out << "],\n";
        out << "      \"caution\": \"" << escape_json(dependency.caution) << "\"\n";
        out << "    }";
        if (index + 1 != result.dependencies.size()) {
            out << ",";
        }
        out << "\n";
    }

    out << "  ],\n";
    out << "  \"standard_headers\": [\n";
    for (std::size_t index = 0; index < result.standard_headers.size(); ++index) {
        const auto& header = result.standard_headers[index];
        out << "    {\n";
        out << "      \"name\": \"" << escape_json(header.header_name) << "\",\n";
        out << "      \"file_count\": " << header.files.size() << ",\n";
        out << "      \"include_count\": " << header.include_count << "\n";
        out << "    }";
        if (index + 1 != result.standard_headers.size()) {
            out << ",";
        }
        out << "\n";
    }
    out << "  ]\n";
    out << "}\n";
    return out.str();
}

}  // namespace dep_audit
