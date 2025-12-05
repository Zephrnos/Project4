#ifndef BTREE_INDEX_BLOCK_H
#define BTREE_INDEX_BLOCK_H

#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <algorithm>

// Represents an internal node in the B+ Tree
// Structure: [Count (4 bytes)] [ {Key (5 bytes), RBN (4 bytes)} ... ]
class BTreeIndexBlock {
public:
    struct IndexEntry {
        std::string key; // The largest key in the child block
        int rbn;         // The RBN of the child block
    };

    BTreeIndexBlock(uint32_t bSize = 512) : blockSize(bSize) {
        buffer = new char[blockSize];
        clear();
    }

    ~BTreeIndexBlock() {
        delete[] buffer;
    }

    void clear() {
        std::memset(buffer, 0, blockSize);
        entries.clear();
        // Set type to 'I' for Index in the first byte (or use a header struct like BSSBlock)
        // For simplicity, we assume we just pack entries directly after a count.
    }

    // Add a Key/RBN pair to this block
    bool addEntry(const std::string& key, int rbn) {
        // Calculate size: 4 bytes (global count) + existing entries + new entry
        // Entry size = 5 (Zip) + 4 (int) = 9 bytes
        size_t entrySize = 5 + sizeof(int);
        size_t currentSize = sizeof(uint32_t) + (entries.size() * entrySize);
        
        if (currentSize + entrySize > blockSize) {
            return false; // Block is full
        }

        entries.push_back({key, rbn});
        return true;
    }

    // Get the RBN for a specific key (Search logic)
    int search(const std::string& searchKey) {
        // Linear search (or binary search) through entries
        // In B+ Tree, we look for the first key >= searchKey
        for (const auto& entry : entries) {
            if (entry.key >= searchKey) {
                return entry.rbn;
            }
        }
        // If greater than all, typically return the last pointer in a real B-tree,
        // but for this static build, the last key is the "infinity" key for that subtree.
        if (!entries.empty()) return entries.back().rbn;
        return -1;
    }

    // Write to raw buffer
    void pack() {
        std::memset(buffer, 0, blockSize);
        char* ptr = buffer;

        // 1. Write Entry Count
        uint32_t count = entries.size();
        std::memcpy(ptr, &count, sizeof(uint32_t));
        ptr += sizeof(uint32_t);

        // 2. Write Entries
        for (const auto& entry : entries) {
            // Write Key (Fixed 5 bytes)
            std::string k = entry.key;
            if (k.length() > 5) k = k.substr(0, 5);
            else if (k.length() < 5) k.append(5 - k.length(), ' ');
            
            std::memcpy(ptr, k.c_str(), 5);
            ptr += 5;

            // Write RBN
            std::memcpy(ptr, &entry.rbn, sizeof(int));
            ptr += sizeof(int);
        }
    }

    // Read from raw buffer
    void unpack() {
        entries.clear();
        char* ptr = buffer;

        // 1. Read Count
        uint32_t count;
        std::memcpy(&count, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);

        // 2. Read Entries
        for (uint32_t i = 0; i < count; ++i) {
            // Read Key
            char kBuffer[6]; 
            std::memcpy(kBuffer, ptr, 5);
            kBuffer[5] = '\0';
            std::string key(kBuffer);
            ptr += 5;

            // Read RBN
            int rbn;
            std::memcpy(&rbn, ptr, sizeof(int));
            ptr += sizeof(int);

            entries.push_back({key, rbn});
        }
    }

    // File IO helper
    bool write(std::fstream& file, int rbn) {
        pack(); // Ensure buffer is up to date
        file.seekp((long long)rbn * blockSize, std::ios::beg);
        file.write(buffer, blockSize);
        return file.good();
    }

    bool read(std::fstream& file, int rbn) {
        file.seekg((long long)rbn * blockSize, std::ios::beg);
        file.read(buffer, blockSize);
        if (file.good()) {
            unpack();
            return true;
        }
        return false;
    }

    std::string getHighestKey() const {
        if (entries.empty()) return "";
        return entries.back().key;
    }

private:
    uint32_t blockSize;
    char* buffer;
    std::vector<IndexEntry> entries;
};

#endif