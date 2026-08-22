#pragma once

#include <filesystem>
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
    std::vector<SearchResult> search(const std::string& query) const;

    const std::vector<DocumentInfo>& documents() const noexcept { return documents_; }

private:
    std::vector<DocumentInfo> documents_;
    std::unordered_map<std::string, std::unordered_map<int, int>> inverted_index_;

    std::vector<std::string> tokenize(const std::string& text) const;
    std::string normalizeToken(const std::string& token) const;
};
