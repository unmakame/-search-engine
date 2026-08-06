#include "SearchEngine.h"

#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::string directory = ".";
    std::string query;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--path" && i + 1 < argc) {
            directory = argv[++i];
        } else if (arg == "--query" && i + 1 < argc) {
            query = argv[++i];
        }
    }

    SearchEngine engine;
    engine.indexDirectory(directory);

    if (!query.empty()) {
        auto results = engine.search(query);
        std::cout << "Search results for '" << query << "':\n";
        for (const auto& result : results) {
            std::cout << result.title << " (score: " << result.score << ")\n";
        }
    } else {
        std::cout << "Usage: search_engine --path <directory> --query <term>\n";
    }

    return 0;
}
