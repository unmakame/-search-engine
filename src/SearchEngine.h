#pragma once

#include <filesystem>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

struct DocumentInfo {
    int id = -1;
    std::string title;
    std::string path;
    std::string content;
};

struct SearchResult {
    std::string title;
    std::string path;
    double score = 0.0;
    int id = -1;
};

class SearchEngine {
public:
    void indexDirectory(const std::filesystem::path& directory);
    std::vector<SearchResult> search(const std::string& query, std::size_t limit = std::numeric_limits<std::size_t>::max()) const;

    const std::vector<DocumentInfo>& documents() const noexcept { return documents_; }

private:
    std::vector<DocumentInfo> documents_;
    struct TermIndex {
        std::unordered_map<int, double> weights;
        std::vector<int> by_weight;
    };
    std::unordered_map<std::string, TermIndex> inverted_index_;

    std::vector<std::string> tokenize(const std::string& text) const;
    std::string normalizeToken(const std::string& token) const;
};
