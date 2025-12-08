#ifndef BPLUSTREE_H
#define BPLUSTREE_H

#include "BSSFile.h"
#include "BTreeIndexBlock.h"
#include <string>
#include <vector>

class BPlusTree {
public:
    BPlusTree() {}

    // 1. Build the B+ Tree from sorted CSV data (Static Load)
    void build(const std::string& bssFileName, const std::string& inputCsv);

    // 2. Search for a specific record
    void search(const std::string& zipCode);

    // 3. Display Tree Structure (Dump)
    void dumpTree();

private:
    BSSFile bssFile; // Manages the file handle and leaf nodes
    int rootRBN;     // Relative Block Number of the root
    
    // Helper to write a level of index blocks
    // Returns a vector of {LargestKey, RBN} for the level just created
    std::vector<std::pair<std::string, int>> writeIndexLevel(
        std::fstream& file, 
        const std::vector<std::pair<std::string, int>>& childEntries, 
        int& nextFreeRBN, 
        int blockSize
    );
};

#endif