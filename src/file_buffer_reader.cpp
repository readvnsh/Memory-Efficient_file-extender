#include "file_buffer_reader.hpp"

#include <cctype>
#include <fstream>
#include <stdexcept>

FileBufferReader::FileBufferReader(int kb) {
    if (kb < 256 || kb > 1024) {
        throw std::runtime_error("Buffer size must be between 256 and 1024 KB.");
    }
    bufferSize = static_cast<size_t>(kb) * 1024;
    buffer = new char[bufferSize];
}

FileBufferReader::~FileBufferReader() { delete[] buffer; }

size_t FileBufferReader::getBufferSize() const { return bufferSize / 1024; }

void FileBufferReader::processFile(const std::string& filePath, std::unordered_map<std::string, int>& index) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) throw std::runtime_error("Could not open file: " + filePath);

    std::string leftover = "";
    while (file) {
        file.read(buffer, bufferSize);
        std::streamsize bytesRead = file.gcount();
        if (bytesRead <= 0) break;

        std::string currentChunk = leftover + std::string(buffer, bytesRead);
        leftover = "";

        std::string word = "";
        for (size_t i = 0; i < currentChunk.length(); ++i) {
            if (isalnum(static_cast<unsigned char>(currentChunk[i]))) {
                word += static_cast<char>(tolower(static_cast<unsigned char>(currentChunk[i])));
            } else {
                if (!word.empty()) {
                    index[word]++;
                    word = "";
                }
            }
        }

        if (!word.empty() && !file.eof()) {
            leftover = word;
        } else if (!word.empty()) {
            index[word]++;
        }
    }
    file.close();
}
