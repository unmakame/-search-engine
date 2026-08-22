#include "SearchEngine.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

std::string readFileContent(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return {};
    }

    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

bool isTextFile(const std::filesystem::path& path) {
    static const std::unordered_set<std::string> extensions = {
        ".txt", ".md", ".csv", ".json", ".log", ".html", ".htm",
        ".cpp", ".cc", ".cxx", ".h", ".hpp", ".inl"
    };

    return extensions.count(path.extension().string()) > 0;
}

} // namespace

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
    documents_.clear();
    inverted_index_.clear();

    if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory)) {
        return;
    }

    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
        if (entry.is_regular_file() && isTextFile(entry.path())) {
            files.push_back(entry.path());
        }
    }

    std::sort(files.begin(), files.end());

    for (const auto& path : files) {
        DocumentInfo document;
        document.id = static_cast<int>(documents_.size());
        document.title = path.stem().string();
        document.path = path.string();
        document.content = readFileContent(path);
        documents_.push_back(document);

        std::unordered_map<std::string, int> term_counts;
        for (const auto& token : tokenize(document.content)) {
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
    const auto query_tokens = tokenize(query);
    if (query_tokens.empty()) {
        return {};
    }

    std::unordered_map<int, double> score_by_document;
    std::unordered_set<std::string> seen_terms;

    for (const auto& raw_token : query_tokens) {
        const std::string normalized = normalizeToken(raw_token);
        if (normalized.empty() || !seen_terms.insert(normalized).second) {
            continue;
        }

        const auto it = inverted_index_.find(normalized);
        if (it == inverted_index_.end()) {
            continue;
        }

        for (const auto& [document_id, term_frequency] : it->second) {
            if (document_id < 0 || document_id >= static_cast<int>(documents_.size())) {
                continue;
            }

            double score = static_cast<double>(term_frequency);
            const auto& doc = documents_[document_id];
            if (doc.title.find(normalized) != std::string::npos) {
                score += 5.0;
            }

            score_by_document[document_id] += score;
        }
    }

    std::vector<SearchResult> results;
    for (const auto& [document_id, score] : score_by_document) {
        const auto& document = documents_[document_id];
        results.push_back({document.title, document.path, score, document_id});
    }

    std::sort(results.begin(), results.end(), [](const SearchResult& lhs, const SearchResult& rhs) {
        if (lhs.score != rhs.score) {
            return lhs.score > rhs.score;
        }
        return lhs.title < rhs.title;
    });

    return results;
}
