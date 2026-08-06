#include "SearchEngine.h"

#include <filesystem>
#include <iostream>
#include <string>

int main() {
    std::filesystem::path data_dir = std::filesystem::path("data") / "sample_docs";
    SearchEngine engine;
    engine.indexDirectory(data_dir);

    auto results = engine.search("search");
    if (results.empty()) {
        std::cerr << "FAIL: search returned no results\n";
        return 1;
    }

    if (results[0].title != "guide") {
        std::cerr << "FAIL: top result is wrong\n";
        return 2;
    }

    std::cout << "PASS\n";
    return 0;
}
