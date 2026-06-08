#pragma once

#include "dep_audit/analyzer.hpp"

#include <string>

namespace dep_audit {

std::string render_text_report(const ScanResult& result, const ScanOptions& options);
std::string render_json_report(const ScanResult& result, const ScanOptions& options);

}  // namespace dep_audit

