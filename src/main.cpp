#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <fstream>
#include <limits> // For numeric_limits

// Include your existing headers
#include "BSSFile.h"
#include "BSSBlock.h"
#include "ZipCodeRecordBuffer.h"
#include "convertCSV.h"

// Include the new Phase 4 headers
#include "BPlusTree.h" 

using namespace std;

// Files used in the project
const string CSV_FILE = "Data/us_postal_codes.csv";
const string BINARY_DATA_FILE = "Data/newBinaryPCodes.dat";
const string BSS_FILE = "Data/zipCodes.bss";

// --- Helper Functions ---

/**
 * @brief Helper to ensure the raw binary data exists before building BSS/BTree
 */
void ensureBinaryDataExists() {
    ifstream testBin(BINARY_DATA_FILE, ios::binary);
    if (!testBin.good()) {
        cout << "[System] Binary data missing. Rebuilding from CSV...\n";
        // Calls the logic from convertCSV.cpp
        string input = const_cast<string&>(CSV_FILE);
        processFile(input, BINARY_DATA_FILE); 
    }
    testBin.close();
}

/**
 * @brief Search by State: Demonstrates using the file as a "Sequence Set"
 * This ignores the B-Tree Index and scans the linked leaves directly.
 */
void searchByState(const string& bssFileName, const string& stateQuery) {
    cout << "\n=== Sequence Set Search: State '" << stateQuery << "' ===\n";
    
    BSSFile file;
    if (!file.open(bssFileName)) {
        cerr << "Error: Could not open BSS file.\n";
        return;
    }

    const BSSFileHeader& header = file.getHeader();
    int rbn = header.getListHeadRBN(); // Start at the first leaf
    int count = 0;
    
    cout << "Scanning Sequence Set (Linked List)...\n";

    // Traverse the doubly-linked list of data blocks
    while (rbn != -1) {
        BSSBlock block(header.getBlockSize());
        if (!file.readBlock(rbn, block)) break;

        // Unpack records to check State field
        vector<ZipCodeRecordBuffer> records = block.unpackAllRecords();
        for (const auto& rec : records) {
            if (rec.getState() == stateQuery) {
                cout << "  " << rec.getZipCode() << " - " << rec.getPlaceName() << ", " << rec.getState() << "\n";
                count++;
            }
        }
        
        // Follow the pointer to the next leaf block
        rbn = block.getHeader()->successorRBN;
    }

    cout << "Total records found for " << stateQuery << ": " << count << "\n";
    file.close();
}

void printUsage(const char* progName) {
    cout << "\nUsage:\n";
    cout << "  " << progName << " --build\n";
    cout << "      Builds the Static B+ Tree from the data file.\n";
    cout << "  " << progName << " -search <zipcode>\n";
    cout << "      Searches for a specific Zip Code using the B+ Tree Index.\n";
    cout << "  " << progName << " -state <state_abbr>\n";
    cout << "      Searches for all records in a State using the Sequence Set (Linked Leaves).\n";
    cout << "  " << progName << " --dump\n";
    cout << "      Dumps the tree structure/blocks for debugging.\n";
    cout << "  " << progName << " --test\n";
    cout << "      Runs the automated test driver sequence.\n";
}

// --- Main Driver ---

int main(int argc, char* argv[]) {
    BPlusTree tree;

    // Handle no arguments -> Show usage
    if (argc < 2) {
        printUsage(argv[0]);
        return 0;
    }

    string command = argv[1];

    if (command == "--build") {
        ensureBinaryDataExists();
        // The Build process:
        // 1. Creates the Sequence Set (BSS)
        // 2. Builds the B-Tree Index layers on top
        tree.build(BSS_FILE, BINARY_DATA_FILE);
        cout << "[Success] B+ Tree built in '" << BSS_FILE << "'.\n";
    }
    else if (command == "-search") {
        if (argc < 3) {
            cerr << "Error: Missing zipcode argument.\n";
            return 1;
        }
        string zip = argv[2];
        // Uses the B+ Tree Index logic (Random Access)
        tree.search(zip); 
    }
    else if (command == "-state") {
        if (argc < 3) {
            cerr << "Error: Missing state argument.\n";
            return 1;
        }
        string state = argv[2];
        // Uses the Sequence Set logic (Sequential Access)
        searchByState(BSS_FILE, state);
    }
    else if (command == "--dump") {
        // Helpful for debugging the structure
        tree.dumpTree();
    }
    else if (command == "--test") {
        cout << "========================================\n";
        cout << "       B+ TREE AUTOMATED TEST DRIVER    \n";
        cout << "========================================\n";

        // 1. Preparation
        ensureBinaryDataExists();
        
        // 2. Build Test
        cout << "\n[TEST 1] Building B+ Tree...\n";
        tree.build(BSS_FILE, BINARY_DATA_FILE);

        // 3. Search Test (Valid)
        cout << "\n[TEST 2] Index Search (Valid Records)...\n";
        vector<string> testZips = {"10001", "90210", "60601"};
        for(const auto& zip : testZips) {
            tree.search(zip);
        }

        // 4. Search Test (Invalid)
        cout << "\n[TEST 3] Index Search (Invalid Records)...\n";
        tree.search("00000"); // Should fail gracefully

        // 5. Sequence Set Test
        cout << "\n[TEST 4] Sequence Set Scan (State Search)...\n";
        // Searching for a small state or specific case
        searchByState(BSS_FILE, "VI"); // Virgin Islands (usually small # of records)

        cout << "\n[TEST COMPLETE] All driver tests finished.\n";
    }
    else {
        cerr << "Unknown command: " << command << "\n";
        printUsage(argv[0]);
        return 1;
    }

    return 0;
}