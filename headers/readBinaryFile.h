/**
 * @file readBinaryFile.h
 * @brief Declares a helper for dumping or converting binary data files.
 */

#ifndef readBinaryFile_h
#define readBinaryFile_h
#include <iostream>
#include <string>
#include <fstream>

/**
 * @brief Reads a binary input file and writes a human-readable or converted output file.
 * @param inputFileName Path to the binary input file.
 * @param outputFileName Path to the text/CSV/debug output file.
 */
void readBinaryFile(const std::string& inputFileName, const std::string& outputFileName);

#endif // readBinaryFile_h