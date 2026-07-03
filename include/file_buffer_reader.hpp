#ifndef FILE_BUFFER_READER_HPP
#define FILE_BUFFER_READER_HPP

#include <string>
#include <unordered_map>

// Reads a file incrementally through a fixed-size buffer (256KB-1024KB)
// and tokenizes it into a word-frequency index. Memory usage depends
// only on the buffer size and the number of unique words, never on the
// total size of the file being processed.
class FileBufferReader {
private:
    size_t bufferSize;
    char* buffer;

public:
    explicit FileBufferReader(int kb);
    ~FileBufferReader();

    // Non-copyable: this class owns a raw heap buffer.
    FileBufferReader(const FileBufferReader&) = delete;
    FileBufferReader& operator=(const FileBufferReader&) = delete;

    size_t getBufferSize() const;

    void processFile(const std::string& filePath, std::unordered_map<std::string, int>& index);
};

#endif // FILE_BUFFER_READER_HPP
