#pragma once
#include <cstddef>
#include <fstream>
#include <algorithm>
#include <cctype>

static const std::size_t DM_CAPACITY = 64;
static const char* DM_DUMP_FILE = "dump.dat";

template<typename T>
class DataManager {
private:
    T      data[DM_CAPACITY];
    size_t size;

    void flushToDump() {
        if (size == 0) return;
        std::ofstream ofs(DM_DUMP_FILE, std::ios::binary | std::ios::app);
        if (!ofs) return;
        ofs.write(reinterpret_cast<const char*>(data), sizeof(T) * size);
        ofs.close();
        size = 0;
    }

    void loadFromDump() {
        std::ifstream ifs(DM_DUMP_FILE, std::ios::binary | std::ios::ate);
        if (!ifs) return; // файла нет или пуст

        std::streamsize fileSize = ifs.tellg();
        if (fileSize <= 0) return;

        std::size_t totalCount = static_cast<std::size_t>(fileSize / sizeof(T));
        if (totalCount == 0) return;

        
        std::size_t toRead = (totalCount >= DM_CAPACITY) ? DM_CAPACITY : totalCount;
        std::streamoff offset = static_cast<std::streamoff>((totalCount - toRead) * sizeof(T));
        ifs.seekg(offset, std::ios::beg);
        ifs.read(reinterpret_cast<char*>(data), sizeof(T) * toRead);
        size = toRead;
        ifs.close();
      
    }

    void insertSorted(const T& elem) {
        if (size >= DM_CAPACITY) {
            flushToDump();
        }
        // бинарный поиск позиции
        size_t pos = 0;
        while (pos < size&& data[pos] <= elem) ++pos;
        for (size_t i = size; i > pos; --i) {
            data[i] = data[i - 1];
        }
        data[pos] = elem;
        ++size;
    }

public:
    DataManager() : size(0) {}
    T* begin() { return data; }
    T* end() { return data + size; }
    const T* begin() const { return data; }
    const T* end()   const { return data + size; }

    void push(T elem) {
        insertSorted(elem);
    }

    void push(T elems[], size_t n) {
        for (size_t i = 0; i < n; ++i) {
            insertSorted(elems[i]);
        }
    }

    T peek() const {
        if (size < 2) {
            return T{}; // 0 для чисел, '\0' для char и т.п.
        }
        return data[size - 2];
    }
    T pop() {
        if (size == 0) {
            return T{};
        }
        T result = data[size - 1];
        --size;
        if (size == 0) {
            loadFromDump();
        }
        return result;
    }
};

// ----------------- Специализация для char -----------------

template<>
class DataManager<char> {
private:
    char   data[DM_CAPACITY];
    size_t size;

    void flushToDump() {
        if (size == 0) return;
        std::ofstream ofs(DM_DUMP_FILE, std::ios::binary | std::ios::app);
        if (!ofs) return;
        ofs.write(reinterpret_cast<const char*>(data), sizeof(char) * size);
        ofs.close();
        size = 0;
    }

    void loadFromDump() {
        std::ifstream ifs(DM_DUMP_FILE, std::ios::binary | std::ios::ate);
        if (!ifs) return;

        std::streamsize fileSize = ifs.tellg();
        if (fileSize <= 0) return;

        std::size_t totalCount = static_cast<std::size_t>(fileSize / sizeof(char));
        if (totalCount == 0) return;

        std::size_t toRead = (totalCount >= DM_CAPACITY) ? DM_CAPACITY : totalCount;
        std::streamoff offset = static_cast<std::streamoff>((totalCount - toRead) * sizeof(char));
        ifs.seekg(offset, std::ios::beg);
        ifs.read(reinterpret_cast<char*>(data), sizeof(char) * toRead);
        size = toRead;
        ifs.close();
    }

    void insertSorted(char ch) {
        if (std::ispunct(static_cast<unsigned char>(ch))) {
            ch = '_';
        }
        if (size >= DM_CAPACITY) {
            flushToDump();
        }
        size_t pos = 0;
        while (pos < size&& data[pos] <= ch) ++pos;
        for (size_t i = size; i > pos; --i) {
            data[i] = data[i - 1];
        }
        data[pos] = ch;
        ++size;
    }

public:
    DataManager() : size(0) {}

    char* begin() { return data; }
    char* end() { return data + size; }
    const char* begin() const { return data; }
    const char* end()   const { return data + size; }

    void push(char elem) {
        insertSorted(elem);
    }

    void push(char elems[], size_t n) {
        for (size_t i = 0; i < n; ++i) {
            insertSorted(elems[i]);
        }
    }

    char peek() const {
        if (size < 2) {
            return 0;
        }
        return data[size - 2];
    }

    char pop() {
        if (size == 0) {
            return 0;
        }
        char result = data[size - 1];
        --size;
        if (size == 0) {
            loadFromDump();
        }
        return result;
    }

    char popUpper() {
        char ch = pop();
        return static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }

    char popLower() {
        char ch = pop();
        return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
};
