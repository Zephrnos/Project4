#include "BPlusTree.h"
#include "BSSFileHeader.h"
#include <iomanip>

void BPlusTree::build(const std::string& bssFileName, const std::string& inputCsv) {
    std::cout << "=== Building B+ Tree (Bottom-Up) ===\n";

    // Step 1: Create the Sequence Set (Leaves)
    if (!bssFile.create(bssFileName, inputCsv)) {
        std::cerr << "Failed to create sequence set.\n";
        return;
    }
    
    // Close the file to flush buffers, then reopen in read/write
    bssFile.close();
    
    std::fstream file(bssFileName, std::ios::in | std::ios::out | std::ios::binary);
    if (!file) {
        std::cerr << "Error re-opening file for indexing.\n";
        return;
    }

    // Read header to get context
    BSSFileHeader header;
    header.read(file);
    
    // Step 2: Harvest the Leaf Info (Layer 0)
    std::vector<std::pair<std::string, int>> currentLevelEntries;
    int rbn = header.getListHeadRBN();
    int blockSize = header.getBlockSize();
    BSSBlock block(blockSize);

    std::cout << "Harvesting leaves...\n";
    while (rbn != -1) {
        block.read(file, rbn, blockSize);
        currentLevelEntries.push_back({block.getHighestKey(), rbn});
        rbn = block.getHeader()->successorRBN;
    }

    // Step 3: Build Index Levels
    int nextRBN = header.getBlockCount(); 
    
    // Build levels until we fit in one block (Root)
    while (currentLevelEntries.size() > 1) {
        std::cout << "Building Index Level: " << currentLevelEntries.size() << " nodes -> ";
        currentLevelEntries = writeIndexLevel(file, currentLevelEntries, nextRBN, blockSize);
        std::cout << currentLevelEntries.size() << " parents created.\n";
    }

    if (currentLevelEntries.empty()) {
        std::cerr << "Error: No entries found to build index.\n";
        return;
    }

    // The single remaining entry points to the actual Root Block
    // NOTE: In the writeIndexLevel logic, the block we just wrote is the one
    // whose key is in currentLevelEntries[0]. But the RBN of that block
    // is nextRBN - 1 (since we incremented after writing).
    
    rootRBN = nextRBN - 1;
    std::cout << "Root generated at RBN: " << rootRBN << "\n";

    // Step 4: Update Header with Root Info
    header.setRootRBN(rootRBN);
    header.setBlockCount(nextRBN); // Update total block count
    header.write(file);
    
    file.close();
}

std::vector<std::pair<std::string, int>> BPlusTree::writeIndexLevel(
    std::fstream& file, 
    const std::vector<std::pair<std::string, int>>& children, 
    int& nextRBN, 
    int blockSize) 
{
    std::vector<std::pair<std::string, int>> parentEntries;
    BTreeIndexBlock idxBlock(blockSize);
    
    for (const auto& child : children) {
        if (!idxBlock.addEntry(child.first, child.second)) {
            // Block full, write it
            idxBlock.write(file, nextRBN);
            parentEntries.push_back({idxBlock.getHighestKey(), nextRBN});
            
            nextRBN++;
            idxBlock.clear();
            idxBlock.addEntry(child.first, child.second);
        }
    }

    // Write final block
    if (idxBlock.getHighestKey() != "") {
        idxBlock.write(file, nextRBN);
        parentEntries.push_back({idxBlock.getHighestKey(), nextRBN});
        nextRBN++;
    }

    return parentEntries;
}

void BPlusTree::search(const std::string& zipCode) {
    // Open the BSS File to read the header
    if (!bssFile.open("Data/zipCodes.bss")) {
        std::cerr << "Error: Could not open BSS file.\n";
        return;
    }

    // Recover Root RBN from header
    const BSSFileHeader& header = bssFile.getHeader();
    int currentRBN = header.getRootRBN();
    int blockSize = header.getBlockSize();
    
    if (currentRBN == 0 || currentRBN == -1) {
        std::cout << "Tree root invalid. Did you run --build?\n";
        return;
    }

    std::cout << "\n[B+ Tree Search] Looking for ZIP: " << zipCode << "\n";
    std::cout << "  Starting at Root RBN: " << currentRBN << "\n";

    // We need direct file access for peeking types
    // BSSFile doesn't expose the stream easily for seeking arbitrary offsets without reading a block.
    // We will use BSSFile::readBlock for leaves, but we need a local IndexBlock for indexes.
    
    // Descent Phase
    bool isLeaf = false;
    // Safety break
    int hops = 0; 
    
    // We need a separate fstream because BSSFile logic is tightly coupled to BSSBlock
    std::fstream rawFile("Data/zipCodes.bss", std::ios::in | std::ios::binary);

    while (!isLeaf && hops < 20) {
        hops++;
        
        // Peek at the block type to see if we hit a leaf
        // Offset 12 is blockType in BSSBlock::BlockHeader
        char typePeek = 0;
        rawFile.seekg((long long)currentRBN * blockSize + 12, std::ios::beg);
        rawFile.read(&typePeek, 1);
        
        if (typePeek == 'A') {
            isLeaf = true;
            // Don't change currentRBN, this IS the leaf
        } else {
            // It's an Index Block
            BTreeIndexBlock ib(blockSize);
            if (!ib.read(rawFile, currentRBN)) {
                std::cerr << "  Error reading index block " << currentRBN << "\n";
                return;
            }
            
            int nextRBN = ib.search(zipCode);
            std::cout << "  Index Block " << currentRBN << " guides to RBN " << nextRBN << "\n";
            currentRBN = nextRBN;
        }
    }

    // Leaf Phase
    BSSBlock leaf(blockSize);
    if (bssFile.readBlock(currentRBN, leaf)) {
        std::cout << "  Reached Leaf Block " << currentRBN << ". Scanning records...\n";
        auto records = leaf.unpackAllRecords();
        bool found = false;
        for(const auto& rec : records) {
            if (rec.getZipCode() == zipCode) {
                std::cout << "  >> MATCH FOUND: ";
                rec.print();
                found = true;
                break;
            }
        }
        if (!found) std::cout << "  >> Record not found in target leaf.\n";
    }
    
    bssFile.close();
    rawFile.close();
}

void BPlusTree::dumpTree() {
    std::cout << "\n=== Dumping B+ Tree Structure ===\n";
    
    std::fstream file("Data/zipCodes.bss", std::ios::in | std::ios::binary);
    if (!file) {
        std::cerr << "Error opening file.\n";
        return;
    }
    
    // Read Header
    BSSFileHeader header;
    header.read(file);
    
    int maxRBN = header.getBlockCount();
    int blockSize = header.getBlockSize();
    int root = header.getRootRBN();

    std::cout << "Header Info:\n";
    std::cout << "  Block Count: " << maxRBN << "\n";
    std::cout << "  Root RBN:    " << root << "\n";
    std::cout << "-------------------------------------------\n";

    for(int i = 0; i < maxRBN; i++) {
        // Peek type
        char typePeek = 0;
        file.seekg((long long)i * blockSize + 12, std::ios::beg);
        file.read(&typePeek, 1);
        
        if (typePeek == 'A') {
            // Data Block
            BSSBlock b(blockSize);
            b.read(file, i, blockSize);
            std::cout << "[RBN " << std::setw(3) << i << "] LEAF  | Records: " 
                      << b.getHeader()->recordCount << " | Highest: " << b.getHighestKey() << "\n";
        } 
        else if (typePeek == 'V') {
            std::cout << "[RBN " << std::setw(3) << i << "] AVAIL \n";
        }
        else {
            // Index Block (or Header at 0, though Header usually has specific signature)
            if (i == 0) {
                 std::cout << "[RBN " << std::setw(3) << i << "] FILE HEADER\n";
            } else {
                BTreeIndexBlock ib(blockSize);
                ib.read(file, i);
                std::cout << "[RBN " << std::setw(3) << i << "] INDEX | Highest: " 
                          << ib.getHighestKey() << "\n";
            }
        }
    }
    std::cout << "-------------------------------------------\n";
}