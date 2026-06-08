#include "dep_audit/analyzer.hpp"
#include "dep_audit/report.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_usage() {
    std::cerr
        << "Usage:\n"
        << "  potassium scan <path> [--json] [--show-files] [--top N] [--ignore pattern]\n";
}

std::string take_value(const std::vector<std::string>& args, std::size_t& index, const std::string& option) {
    if (index + 1 >= args.size()) {
        throw std::runtime_error("Missing value for option: " + option);
    }
    ++index;
    return args[index];
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 3) {
            print_usage();
            return 1;
        }

        const std::vector<std::string> args(argv + 1, argv + argc);
        if (args[0] != "scan") {
            print_usage();
            return 1;
        }

        dep_audit::ScanOptions options;
        options.root = std::filesystem::path(args[1]);

        for (std::size_t index = 2; index < args.size(); ++index) {
            const auto& arg = args[index];
            if (arg == "--json") {
                options.json = true;
            } else if (arg == "--show-files") {
                options.show_files = true;
            } else if (arg == "--ignore") {
                options.ignored_paths.push_back(take_value(args, index, arg));
            } else if (arg == "--top") {
                options.top = static_cast<std::size_t>(std::stoul(take_value(args, index, arg)));
            } else {
                std::cerr << "Unknown option: " << arg << "\n";
                print_usage();
                return 1;
            }
        }

        dep_audit::Analyzer analyzer;
        const auto result = analyzer.scan(options);

        if (!std::filesystem::exists(options.root)) {
            std::cerr << "Path does not exist: " << options.root << "\n";
            return 1;
        }

        if (options.json) {
            std::cout << dep_audit::render_json_report(result, options);
        } else {
            std::cout << dep_audit::render_text_report(result, options);
        }
    } catch (const std::exception& exception) {
        std::cerr << "Error: " << exception.what() << "\n";
        return 1;
    }

    return 0;
}
