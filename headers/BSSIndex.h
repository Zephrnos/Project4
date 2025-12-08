/**
 * @file BSSIndex.h
 * @brief Declares BSSIndex, an index structure for locating blocks in the BSS file.
 */
#ifndef BSSINDEX_H
#define BSSINDEX_H

#include <string>
#include <map>
#include <fstream>
#include <iostream>
#include <cstdint>

// Forward declarations to avoid circular dependency
class BSSFile;
class BSSFileHeader;
class BSSBlock;

/**
 * @brief Index for the Blocked Sequence Set file
 *
 * Maps the highest key in each block to its RBN for efficient searching.
 * This allows binary search through blocks instead of sequential scanning.
 */
class BSSIndex {
public:
    BSSIndex() = default;

    /**
     * @brief Builds the index by scanning all blocks in the BSS file.
     * @param bssFile Reference to an open BSSFile.
     */
    void build(BSSFile& bssFile);

    /**
     * @brief Finds the RBN of the block that may contain the given key.
     * @param key Search key.
     * @return RBN or -1 if not found.
     */
    int findRBN(const std::string& key) const;

    /**
     * @brief Writes the index to a binary file.
     * @param filename Output index filename.
     * @return True on success.
     */
    bool write(const std::string& filename) const;

    /**
     * @brief Reads the index from a binary file.
     * @param filename Input index filename.
     * @return True on success.
     */
    bool read(const std::string& filename);

    /**
     * @brief Prints the index contents.
     * @param os Output stream.
     */
    void dump(std::ostream& os) const;

private:
    std::map<std::string, int> indexMap;  // Maps highest key -> RBN
};

#endif // BSSINDEX_H