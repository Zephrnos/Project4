/**
 * @file BPlusTree.h
 * @brief B+ Tree class for building, searching, and dumping a disk-based index.
 */

#ifndef BPLUSTREE_H
#define BPLUSTREE_H

#include "BSSFile.h"
#include "BTreeIndexBlock.h"
#include <string>
#include <vector>

/**
 * @class BPlusTree
 * @brief Manages static B+ Tree creation and lookup on a blocked file.
 */
class BPlusTree {
public:
    BPlusTree() {}

    /**
     * @brief Builds the B+ Tree above the sequence-set file.
     * @param bssFileName Output file name.
     * @param inputCsv Source CSV for sequence-set creation.
     */
    void build(const std::string& bssFileName, const std::string& inputCsv);

    /**
     * @brief Searches for a record by ZIP Code.
     * @param zipCode Key to search for.
     */
    void search(const std::string& zipCode);

    /**
     * @brief Dumps all blocks and structure of the B+ Tree.
     */
    void dumpTree();

private:
    BSSFile bssFile; // Manages the file handle and leaf nodes
    int rootRBN;     // Relative Block Number of the root
    
    /**
     * @brief Creates one index level above child blocks.
     * @param file Open file stream.
     * @param childEntries Child (key, RBN) pairs.
     * @param nextFreeRBN Next available RBN.
     * @param blockSize Block size in bytes.
     * @return Parent (key, RBN) pairs.
     */
    std::vector<std::pair<std::string, int>> writeIndexLevel(
        std::fstream& file, 
        const std::vector<std::pair<std::string, int>>& childEntries, 
        int& nextFreeRBN, 
        int blockSize
    );
};

#endif