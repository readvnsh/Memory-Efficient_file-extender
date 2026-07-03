# Architecture Diagram

```mermaid
classDiagram
    class FileBufferReader {
        -size_t bufferSize
        -char* buffer
        +FileBufferReader(int kb)
        +~FileBufferReader()
        +getBufferSize() size_t
        +processFile(filePath, index) void
    }

    class Query {
        <<abstract>>
        +execute(allVersions) void*
    }

    class WordCountQuery {
        -string version
        -string word
        +execute(allVersions) void
    }

    class DiffQuery {
        -string v1
        -string v2
        -string word
        +execute(allVersions) void
    }

    class TopKQuery {
        -string version
        -int k
        +execute(allVersions) void
    }

    Query <|-- WordCountQuery
    Query <|-- DiffQuery
    Query <|-- TopKQuery

    class main {
        +parse CLI args
        +build versionedIndices
        +dispatch Query
    }

    main --> FileBufferReader : uses
    main --> Query : creates & executes
    FileBufferReader --> "unordered_map~string,int~" : populates per version
```

## Data Flow

```mermaid
flowchart LR
    A["Log file(s) on disk"] --> B["FileBufferReader\n(fixed-size buffer read)"]
    B --> C["Tokenizer\n(isalnum + tolower)"]
    C --> D["Per-version\nunordered_map&lt;word,count&gt;"]
    D --> E["versionedIndices\nunordered_map&lt;version,index&gt;"]
    E --> F{"Query type"}
    F -->|word| G[WordCountQuery]
    F -->|diff| H[DiffQuery]
    F -->|top| I[TopKQuery]
    G --> J["Console output"]
    H --> J
    I --> J
```

## Component Responsibilities

| Component | File(s) | Responsibility |
|---|---|---|
| `FileBufferReader` | `include/file_buffer_reader.hpp`, `src/file_buffer_reader.cpp` | Buffered file I/O and tokenization; owns the fixed-size read buffer |
| `Query` (+ subclasses) | `include/query.hpp`, `include/word_count_query.hpp`, `include/diff_query.hpp`, `include/top_k_query.hpp` and matching `.cpp` files | Polymorphic query execution against the versioned index |
| `reporting` | `include/reporting.hpp`, `src/reporting.cpp` | Overloaded result printers + `displayMetric<T>` template for run statistics |
| `string_utils` | `include/string_utils.hpp`, `src/string_utils.cpp` | Case-normalization helper (`toLowerCopy`) shared by query lookups |
| `main` | `src/main.cpp` | CLI argument parsing and orchestration |
