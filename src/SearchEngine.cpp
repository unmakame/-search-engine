#include "SearchEngine.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace {
std::string readFileContent(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::in | std::ios::binary);
    if (!stream) {
        return {};
    }

    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}
}

std::vector<std::string> SearchEngine::tokenize(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string current;

    for (char ch : text) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            current.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        } else if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

std::string SearchEngine::normalizeToken(const std::string& token) const {
    std::string normalized;
    for (char ch : token) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            normalized.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        }
    }
    return normalized;
}

void SearchEngine::indexDirectory(const std::filesystem::path& directory) {
    if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory)) {
        return;
    }

    documents_.clear();
    inverted_index_.clear();

    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
        if (entry.is_regular_file()) {
            const auto extension = entry.path().extension().string();
            if (extension == ".txt" || extension == ".md") {
                files.push_back(entry.path());
            }
        }
    }

    std::sort(files.begin(), files.end());

    for (const auto& path : files) {
        Document document;
        document.id = static_cast<int>(documents_.size());
        document.title = path.stem().string();
        document.content = readFileContent(path);

        documents_.push_back(document);

        auto tokens = tokenize(document.content);
        std::unordered_map<std::string, int> term_counts;
        for (const auto& token : tokens) {
            const std::string normalized = normalizeToken(token);
            if (normalized.empty()) {
                continue;
            }
            ++term_counts[normalized];
        }

        for (const auto& [term, count] : term_counts) {
            inverted_index_[term][document.id] = count;
        }
    }
}

std::vector<SearchResult> SearchEngine::search(const std::string& query) const {
    std::vector<std::string> query_tokens = tokenize(query);
    if (query_tokens.empty()) {
        return {};
    }

    std::unordered_map<int, double> score_by_document;
    for (const auto& token : query_tokens) {
        std::string normalized = normalizeToken(token);
        if (normalized.empty()) {
            continue;
        }

        auto it = inverted_index_.find(normalized);
        if (it == inverted_index_.end()) {
            continue;
        }

        for (const auto& [doc_id, count] : it->second) {
            double relevance = static_cast<double>(count);
            const auto& title = documents_[doc_id].title;
            if (title.find(normalized) != std::string::npos) {
                relevance += 5.0;
            }
            score_by_document[doc_id] += relevance;
        }
    }

    std::vector<SearchResult> results;
    for (const auto& [doc_id, score] : score_by_document) {
        if (doc_id < 0 || doc_id >= static_cast<int>(documents_.size())) {
            continue;
        }
        results.push_back({documents_[doc_id].title, score, doc_id});
    }

    std::sort(results.begin(), results.end(), [](const SearchResult& lhs, const SearchResult& rhs) {
        if (lhs.score != rhs.score) {
            return lhs.score > rhs.score;
        }
        return lhs.title < rhs.title;
    });

    return results;
}
