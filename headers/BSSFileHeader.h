/**
 * @file BSSFileHeader.h
 * @brief Defines BSSFileHeader, the master header for the sequence-set file.
 */

#ifndef BSSFILEHEADER_H
#define BSSFILEHEADER_H

#include <cstdint>
#include <fstream>
#include <string>
#include <cstring>
#include <vector>

/**
 * @class BSSFileHeader
 * @brief Stores metadata for the Blocked Sequence Set file, including root RBN.
 */
class BSSFileHeader {

private:
    int rootRBN;

public:
    /**
     * @brief Constructs a header with default schema and parameters.
     * @param bSize Block size in bytes.
     */
    BSSFileHeader(uint32_t bSize = 512): 
        version(1), headerRecordSize(sizeof(BSSFileHeader)),
        blockSize(bSize), minBlockCapacity(50), recordCount(0),
        blockCount(0), listHeadRBN(-1), availHeadRBN(-1), 
        rootRBN(0), // INITIALIZE ROOT RBN
        stale(false),
        recordSizeFieldBytes(4), sizeFormatType('B'),
        fieldCount(6), primaryKeyFieldIndex(0)
    {
        memset(fileStructureType, 0, sizeof(fileStructureType));
        strncpy(fileStructureType, "BSS_COMMA_LEN_IND", sizeof(fileStructureType) - 1);
        
        std::memset(indexFileName, 0, sizeof(indexFileName));
        std::strncpy(indexFileName, "data/zip_bss.idx", sizeof(indexFileName) - 1);

        std::memset(fieldNames,   0, sizeof(fieldNames));
        std::memset(fieldTypes,   0, sizeof(fieldTypes));
        std::memset(fieldFormats, 0, sizeof(fieldFormats));

        setFieldSchema(0, "ZipCode",   "CHAR",   "TEXT");
        setFieldSchema(1, "PlaceName", "CHAR",   "TEXT");
        setFieldSchema(2, "State",     "CHAR",   "TEXT");
        setFieldSchema(3, "County",    "CHAR",   "TEXT");
        setFieldSchema(4, "Latitude",  "DOUBLE", "NUMERIC");
        setFieldSchema(5, "Longitude", "DOUBLE", "NUMERIC");
    }

    /**
     * @brief Writes the header to the start of the file.
     * @param file Output file stream.
     * @return True on success.
     */
    bool write(std::fstream& file) const {
        file.seekp(0, std::ios::beg);
        size_t writeSize = (sizeof(BSSFileHeader) < blockSize) ? sizeof(BSSFileHeader) : blockSize;
        file.write(reinterpret_cast<const char*>(this), writeSize);
        
        if (writeSize < blockSize) {
            std::vector<char> padding(blockSize - writeSize, 0);
            file.write(padding.data(), padding.size());
        }
        return file.good();
    }

    /**
     * @brief Reads the header from the start of the file.
     * @param file Input file stream.
     * @return True on success.
     */
    bool read(std::fstream& file) {
        file.seekg(0, std::ios::beg);
        file.read(reinterpret_cast<char*>(this), sizeof(BSSFileHeader));
        return file.good();
    }

    // --- Accessors and Mutators ---
    uint32_t getBlockSize() const { return blockSize; }
    uint32_t getRecordCount() const { return recordCount; }
    uint32_t getBlockCount() const { return blockCount; }
    int getListHeadRBN() const { return listHeadRBN; }
    int getAvailHeadRBN() const { return availHeadRBN; }
    
    /** @brief Gets the root RBN for the B+Tree. */
    int getRootRBN() const { return rootRBN; }
    void setRootRBN(int rbn) { rootRBN = rbn; }

    void setRecordCount(uint32_t count) { recordCount = count; }
    void setBlockCount(uint32_t count) { blockCount = count; }
    void setListHeadRBN(int rbn) { listHeadRBN = rbn; }
    void setAvailHeadRBN(int rbn) { availHeadRBN = rbn; }

    /** @brief Sets the root RBN for the B+Tree. */
    uint32_t getRecordSizeFieldBytes() const { return recordSizeFieldBytes; }
    void setRecordSizeFieldBytes(uint32_t v) { recordSizeFieldBytes = v; }
    char getSizeFormatType() const { return sizeFormatType; }
    void setSizeFormatType(char t) { sizeFormatType = t; }

    std::string getIndexFileName() const { return std::string(indexFileName); }
    void setIndexFileName(const std::string& name) {
        std::memset(indexFileName, 0, sizeof(indexFileName));
        std::strncpy(indexFileName, name.c_str(), sizeof(indexFileName) - 1);
    }

    uint16_t getFieldCount() const { return fieldCount; }
    void     setFieldCount(uint16_t c) { fieldCount = c; }

    std::string getFieldName(uint16_t i) const { return (i < fieldCount) ? std::string(fieldNames[i]) : ""; }
    std::string getFieldType(uint16_t i) const { return (i < fieldCount) ? std::string(fieldTypes[i]) : ""; }
    std::string getFieldFormat(uint16_t i) const { return (i < fieldCount) ? std::string(fieldFormats[i]) : ""; }

    uint16_t getPrimaryKeyFieldIndex() const { return primaryKeyFieldIndex; }
    void     setPrimaryKeyFieldIndex(uint16_t idx) { primaryKeyFieldIndex = idx; }

private:
    /**
     * @brief Sets schema information for a field.
     * @param i Index of the field.
     * @param name Field name.
     * @param type Field type.
     * @param format Format string.
     */
    void setFieldSchema(uint16_t i, const char* name, const char* type, const char* format) {
        if (i >= 6) return;
        std::strncpy(fieldNames[i],   name,   sizeof(fieldNames[i])   - 1);
        std::strncpy(fieldTypes[i],   type,   sizeof(fieldTypes[i])   - 1);
        std::strncpy(fieldFormats[i], format, sizeof(fieldFormats[i]) - 1);
    }
    
    char fileStructureType[32];
    uint32_t version;
    uint32_t headerRecordSize;
    uint32_t blockSize;
    uint32_t minBlockCapacity;
    uint32_t recordCount;
    uint32_t blockCount;
    int listHeadRBN;
    int availHeadRBN;
    
    int rootRBN; // NEW FIELD FOR B+ TREE ROOT
    
    bool stale;
    uint32_t recordSizeFieldBytes;
    char     sizeFormatType;
    char     indexFileName[64];
    uint16_t fieldCount;
    uint16_t primaryKeyFieldIndex;
    char fieldNames[6][32];
    char fieldTypes[6][16];
    char fieldFormats[6][16];
};

#endif // BSSFILEHEADER_H