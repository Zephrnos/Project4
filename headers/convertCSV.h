/**
 * @file convertCSV.h
 * @brief Declares helper functions for CSV and binary postal-code conversion.
 */

#ifndef convertCSV_h
#define convertCSV_h

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

/**
 * @brief Writes a length-prefixed record to an output stream.
 * @param output Output binary stream.
 * @param record Record string to write.
 */
void lenRead(std::ofstream& output, const std::string& record);

/**
 * @brief Converts an input file into a length-indicated binary file.
 * @param inputFileName Input CSV or text filename (by reference to allow reuse).
 * @param outputFileName Output binary filename.
 */
void processFile(std::string& inputFileName, const std::string& outputFileName);

/** @brief Converts a binary file back into CSV format. */
void binaryToCSV();



#endif // convertCSV_h
