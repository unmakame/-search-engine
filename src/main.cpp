#include "SearchEngine.h"
#include <filesystem>
#include <iostream>
#include <string>




namespace {

void printUsage(const char* programName) {
    std::cout << "Usage:\n";
    std::cout << "  " << programName << " --path <directory> --query <term>\n";
    std::cout << "  " << programName << " --help\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string directory = ".";
    std::string query;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--path" && i + 1 < argc) {
            directory = argv[++i];
        } else if (arg == "--query" && i + 1 < argc) {
            query = argv[++i];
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

    const auto results = engine.search(query);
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