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

class BSSFile {
public:
    BSSFile();

    bool create(const std::string& bssFilename, const std::string& proj2DatFile);
    bool open(const std::string& bssFilename);
    void close();

    bool readBlock(int rbn, BSSBlock& block);
    bool writeBlock(int rbn, const BSSBlock& block);

    // NEW: Method to write an updated header back to disk
    bool writeHeader(const BSSFileHeader& newHeader);

    void dumpPhysical(std::ostream& os);
    void dumpLogical(std::ostream& os);

    bool addRecord(const ZipCodeRecordBuffer& record);
    bool deleteRecord(const std::string& zipCode);
    int getAvailBlock();
    void addToAvailList(int rbn);

    const BSSFileHeader& getHeader() const;

private:
    bool splitBlock(int fullBlockRBN, const ZipCodeRecordBuffer& newRecord);
    int findInsertionBlock(const std::string& zipCode);
    bool redistributeBlocks(int rbn1, int rbn2);
    bool mergeBlocks(int rbn1, int rbn2);
    bool shouldMerge(const BSSBlock& block1, const BSSBlock& block2) const;
    bool isBelowMinCapacity(const BSSBlock& block) const;
    uint32_t getMinRecordCount() const;

    std::fstream file;
    BSSFileHeader header;
    uint32_t blockSize;
};

#endif // BSSFILE_H