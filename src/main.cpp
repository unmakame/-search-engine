#include "SearchEngine.h"
#include <filesystem>
#include <charconv>
#include <string_view>
#include <iostream>
#include <string>




namespace {

void printUsage(const char* programName) {
    std::cout << "Usage:\n";
    std::cout << "  " << programName << " --path <directory> --query <term> [--top K]\n";
    std::cout << "  " << programName << " --help\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string directory = ".";
    std::string query;
    std::size_t limit = std::numeric_limits<std::size_t>::max();

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--path" && i + 1 < argc) {
            directory = argv[++i];
        } else if (arg == "--query" && i + 1 < argc) {
            query = argv[++i];
        } else if (arg == "--top") {
            if (++i == argc) { printUsage(argv[0]); return 1; }
            std::string_view value(argv[i]);
            auto end = value.data() + value.size();
            auto parsed = std::from_chars(value.data(), end, limit);
            if (parsed.ec != std::errc{} || parsed.ptr != end) { printUsage(argv[0]); return 1; }
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        }
    }

    if (directory.empty() || query.empty()) {
        printUsage(argv[0]);
        return 1;
    }

    SearchEngine engine;
    engine.indexDirectory(directory);

    const auto results = engine.search(query, limit);
    if (results.empty()) {
        std::cout << "No results found for query: '" << query << "'\n";
        return 0;
    }

    std::cout << "Search results for '" << query << "':\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto& result = results[i];
        std::cout << i + 1 << ". " << result.title << "\n";
        std::cout << "   path: " << result.path << "\n";
        std::cout << "   score: " << result.score << "\n";
    }

    return 0;
}


// all
