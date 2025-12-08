/**
 * @file BSSFile.h
 * @brief Manages the blocked sequence-set file and its header.
 */
#ifndef BSSFILE_H
#define BSSFILE_H

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include "BSSFileHeader.h"
#include "BSSBlock.h"
#include "ZipCodeRecordBuffer.h"
#include "BSSIndex.h"
#include "HeaderBuffer.h" 

/**
 * @class BSSFile
 * @brief Wraps file I/O and operations for the sequence-set (BSS) file.
 */
class BSSFile {
public:
    BSSFile();

    /**
     * @brief Creates a new BSS file from an input data file.
     * @param bssFilename Output BSS filename.
     * @param proj2DatFile Input data file (CSV/binary).
     * @return True on success.
     */
    bool create(const std::string& bssFilename, const std::string& proj2DatFile);

    /**
     * @brief Opens an existing BSS file.
     * @param bssFilename Filename to open.
     * @return True on success.
     */
    bool open(const std::string& bssFilename);

    /**
     * @brief Closes the underlying file stream.
     */
    void close();

    /**
     * @brief Reads a block at a given RBN.
     * @param rbn Relative block number.
     * @param block Destination block object.
     * @return True on success.
     */
    bool readBlock(int rbn, BSSBlock& block);

    /**
     * @brief Writes a block at a given RBN.
     * @param rbn Relative block number.
     * @param block Source block object.
     * @return True on success.
     */
    bool writeBlock(int rbn, const BSSBlock& block);

    /**
     * @brief Writes an updated header to disk.
     * @param newHeader Header to store.
     * @return True on success.
     */
    bool writeHeader(const BSSFileHeader& newHeader);

    /**
     * @brief Dumps the physical layout of the file.
     * @param os Output stream.
     */
    void dumpPhysical(std::ostream& os);

    /**
     * @brief Dumps the logical structure of the file.
     * @param os Output stream.
     */
    void dumpLogical(std::ostream& os);

    /**
     * @brief Inserts a record into the sequence set.
     * @param record Record to add.
     * @return True on success.
     */
    bool addRecord(const ZipCodeRecordBuffer& record);

    /**
     * @brief Deletes a record by Zip Code.
     * @param zipCode Zip Code key of the record to delete.
     * @return True on success.
     */
    bool deleteRecord(const std::string& zipCode);

    /**
     * @brief Gets an available block from the avail list.
     * @return RBN of available block or -1 if none.
     */
    int getAvailBlock();

    /**
     * @brief Adds a block to the avail list.
     * @param rbn RBN of the block to add.
     */
    void addToAvailList(int rbn);

    /**
     * @brief Returns a const reference to the file header.
     * @return Header reference.
     */
    const BSSFileHeader& getHeader() const;

private:
    /**
     * @brief Splits a full block and inserts a new record.
     * @param fullBlockRBN RBN of the full block.
     * @param newRecord Record to insert.
     * @return True on success.
     */
    bool splitBlock(int fullBlockRBN, const ZipCodeRecordBuffer& newRecord);

    /**
     * @brief Finds the block where a key should be inserted.
     * @param zipCode Key to locate.
     * @return RBN of insertion block.
     */
    int findInsertionBlock(const std::string& zipCode);

    /**
     * @brief Redistributes records between two neighboring blocks.
     * @param rbn1 First block.
     * @param rbn2 Second block.
     * @return True on success.
     */
    bool redistributeBlocks(int rbn1, int rbn2);

    /**
     * @brief Merges two neighboring blocks.
     * @param rbn1 First block.
     * @param rbn2 Second block.
     * @return True on success.
     */
    bool mergeBlocks(int rbn1, int rbn2);

    /**
     * @brief Checks if two blocks should be merged.
     * @param block1 First block.
     * @param block2 Second block.
     * @return True if merge is recommended.
     */
    bool shouldMerge(const BSSBlock& block1, const BSSBlock& block2) const;

    /**
     * @brief Checks if a block is below minimum capacity.
     * @param block Block to check.
     * @return True if below minimum.
     */
    bool isBelowMinCapacity(const BSSBlock& block) const;

    /**
     * @brief Returns the minimum record count threshold.
     * @return Minimum number of records.
     */
    uint32_t getMinRecordCount() const;

    std::fstream file;
    BSSFileHeader header;
    uint32_t blockSize;
};

#endif // BSSFILE_H