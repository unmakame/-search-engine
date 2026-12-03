#include "SearchEngine.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <queue>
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

    std::vector<std::size_t> document_lengths;
    std::size_t total_length = 0;
    for (const auto& path : files) {
        DocumentInfo document;
        document.id = static_cast<int>(documents_.size());
        document.title = path.stem().string();
        document.path = path.string();
        document.content = readFileContent(path);
        documents_.push_back(document);

        std::unordered_map<std::string, int> term_counts;
        const auto tokens = tokenize(document.content);
        document_lengths.push_back(tokens.size());
        total_length += tokens.size();
        for (const auto& token : tokens) {
            const std::string normalized = normalizeToken(token);
            if (normalized.empty()) {
                continue;
            }
            ++term_counts[normalized];
        }

        for (const auto& [term, count] : term_counts) {
            auto& index = inverted_index_[term];
            index.weights.emplace(document.id, count);
            index.by_weight.push_back(document.id);
        }
    }

    if (total_length == 0) return;

    constexpr double k1 = 1.2;
    constexpr double b = 0.75;
    const double document_count = documents_.size();
    const double average_length = total_length / document_count;
    for (auto& entry : inverted_index_) {
        auto& index = entry.second;
        const double document_frequency = index.weights.size();
        const double idf = std::log1p((document_count - document_frequency + 0.5) /
                                      (document_frequency + 0.5));
        for (auto& [id, weight] : index.weights) {
            const double length_ratio = document_lengths[id] / average_length;
            const double normalization = k1 * (1.0 - b + b * length_ratio);
            weight = idf * (weight * (k1 + 1.0)) / (weight + normalization);
        }
        std::sort(index.by_weight.begin(), index.by_weight.end(), [&](int a, int b) {
            return index.weights.at(a) > index.weights.at(b);
        });
    }
}

std::vector<SearchResult> SearchEngine::search(const std::string& query, std::size_t limit) const {
    if (limit == 0) return {};

    std::vector<const TermIndex*> terms;
    std::unordered_set<std::string> seen_terms;
    for (const auto& token : tokenize(query)) {
        auto it = inverted_index_.find(token);
        if (it != inverted_index_.end() && seen_terms.insert(token).second) {
            terms.push_back(&it->second);
        }
    }

    auto better = [](const SearchResult& a, const SearchResult& b) {
        if (a.score != b.score) return a.score > b.score;
        if (a.title != b.title) return a.title < b.title;
        return a.id < b.id;
    };
    std::priority_queue<SearchResult, std::vector<SearchResult>, decltype(better)> best(better);
    std::unordered_set<int> scored;
    for (std::size_t depth = 0; ; ++depth) {
        double unseen_bound = 0;
        for (const auto* term : terms) {
            if (depth >= term->by_weight.size()) continue;
            const int id = term->by_weight[depth];
            unseen_bound += term->weights.at(id);
            if (!scored.insert(id).second) continue;

            double score = 0;
            for (const auto* other : terms) {
                auto it = other->weights.find(id);
                if (it != other->weights.end()) score += it->second;
            }
            const auto& doc = documents_[id];
            SearchResult candidate{doc.title, doc.path, score, id};
            if (best.size() < limit) {
                best.push(candidate);
            } else if (better(candidate, best.top())) {
                best.pop();
                best.push(candidate);
            }
        }
        // Equality can still change the winner through the title tie-break.
        if (unseen_bound == 0 || (best.size() == limit && best.top().score > unseen_bound)) break;
    }
    std::vector<SearchResult> results;
    while (!best.empty()) {
        results.push_back(best.top());
        best.pop();
    }
    std::reverse(results.begin(), results.end());
    return results;
}
