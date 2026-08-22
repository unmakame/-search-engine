#include "SearchEngine.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

void writeFile(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream << content;
}

} // namespace

int main() {
    const std::filesystem::path test_dir = std::filesystem::path("tests") / "tmp_data";
    std::filesystem::remove_all(test_dir);

    writeFile(test_dir / "guide.txt",
              "Search engine guide. This text explains how a search engine works.\n");
    writeFile(test_dir / "notes.txt",
              "Team notes about the search feature and ranking tests.\n");
    writeFile(test_dir / "roadmap.txt",
              "Roadmap for search quality improvements and release planning.\n");

    SearchEngine engine;
    engine.indexDirectory(test_dir);

    const auto search_results = engine.search("search");
    if (search_results.empty()) {
        std::cerr << "FAIL: search returned no results\n";
        return 1;
    }

    if (search_results[0].title != "guide") {
        std::cerr << "FAIL: top result should be guide\n";
        return 2;
    }

    const auto quality_results = engine.search("search quality");
    if (quality_results.empty()) {
        std::cerr << "FAIL: multi-word search did not work\n";
        return 3;
    }

    std::cout << "PASS\n";
    return 0;
}
