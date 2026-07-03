// Memory-Efficient Versioned File Indexer
//
// Indexes large text/log files using a fixed-size buffer so that memory
// usage stays independent of file size. Supports multiple named file
// "versions" and three query types: word count, version diff, and top-K.
//
// See docs/REPORT.md for the full design write-up and README.md for
// build/run instructions.

#include "diff_query.hpp"
#include "file_buffer_reader.hpp"
#include "query.hpp"
#include "reporting.hpp"
#include "string_utils.hpp"
#include "top_k_query.hpp"
#include "word_count_query.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>

int main(int argc, char* argv[]) {
    auto start = std::chrono::high_resolution_clock::now();

    std::string file1, file2, v1, v2, queryType, wordToken;
    int bufferSizeKb = 256, topK = 10;

    try {
        for (int i = 1; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "--file") file1 = argv[++i];
            else if (arg == "--file1") file1 = argv[++i];
            else if (arg == "--file2") file2 = argv[++i];
            else if (arg == "--version") v1 = argv[++i];
            else if (arg == "--version1") v1 = argv[++i];
            else if (arg == "--version2") v2 = argv[++i];
            else if (arg == "--buffer") bufferSizeKb = std::stoi(argv[++i]);
            else if (arg == "--query") queryType = argv[++i];
            else if (arg == "--word") wordToken = argv[++i];
            else if (arg == "--top") topK = std::stoi(argv[++i]);
        }

        FileBufferReader reader(bufferSizeKb);
        std::unordered_map<std::string, std::unordered_map<std::string, int>> versionedIndices;

        if (!file1.empty()) reader.processFile(file1, versionedIndices[v1]);
        if (!file2.empty()) reader.processFile(file2, versionedIndices[v2]);

        // The index keys are always lowercase (see FileBufferReader::processFile),
        // so the query word must be normalized the same way for matching to be
        // case-insensitive (e.g. "ERROR", "Error", and "error" must all match).
        std::string wordTokenNormalized = toLowerCopy(wordToken);

        Query* q = nullptr;
        if (queryType == "word") q = new WordCountQuery(v1, wordTokenNormalized);
        else if (queryType == "diff") q = new DiffQuery(v1, v2, wordTokenNormalized);
        else if (queryType == "top") q = new TopKQuery(v1, topK);

        if (q) {
            q->execute(versionedIndices);
            delete q;
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = end - start;

        displayMetric("\nAllocated buffer size", bufferSizeKb, "KB");
        displayMetric("Total execution time", elapsed.count(), "seconds");

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
