#include "Validator.h"
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cstdlib>

using namespace std;

void printUsage() {
    cout << "Usage: tag-sentry [options] <file>\n";
    cout << "Options:\n";
    cout << "  -h, --help       Show this help message\n";
    cout << "  -x, --xml        Use XML mode (default)\n";
    cout << "  -H, --html       Use HTML mode\n";
    cout << "  -t, --tree       Print document tree\n";
    cout << "\n";
    cout << "Examples:\n";
    cout << "  tag-sentry file.xml\n";
    cout << "  tag-sentry -H file.html\n";
    cout << "  tag-sentry -t file.xml\n";
}

string readFile(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open file '" << filename << "'\n";
        exit(1);
    }
    
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void printErrors(const vector<Error>& errors) {
    cout << "Errors found:\n";
    for (const Error& error : errors) {
        cout << "Line " << error.line << ", Column " << error.column << ": ";
        
        switch (error.type) {
            case Error::MISMATCHED_TAG:
                cout << "Mismatched closing tag. Expected '</" << error.expectedTag << "', got '</" << error.actualTag << "'";
                break;
            case Error::UNEXPECTED_END_TAG:
                cout << "Unexpected closing tag '</" << error.actualTag << "'";
                break;
            case Error::UNEXPECTED_EOF:
                cout << "Unexpected end of file. Unclosed tag '<" << error.expectedTag << "'";
                break;
            case Error::INVALID_TAG:
                cout << error.message;
                break;
        }
        
        cout << "\n";
    }
}

int main(int argc, char* argv[]) {
    bool isHTML = false;
    bool printTree = false;
    string filename;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        } else if (arg == "-x" || arg == "--xml") {
            isHTML = false;
        } else if (arg == "-H" || arg == "--html") {
            isHTML = true;
        } else if (arg == "-t" || arg == "--tree") {
            printTree = true;
        } else if (filename.empty()) {
            filename = arg;
        } else {
            cerr << "Error: Too many arguments\n";
            printUsage();
            return 1;
        }
    }
    
    if (filename.empty()) {
        cerr << "Error: No input file specified\n";
        printUsage();
        return 1;
    }
    
    // Read file content
    string content = readFile(filename);
    
    // Create validator and validate
    Validator validator(content, isHTML);
    bool isValid = validator.validate();
    
    if (isValid) {
        cout << "Document is valid\n";
    } else {
        printErrors(validator.getErrors());
        return 1;
    }
    
    // Print document tree if requested
    if (printTree) {
        cout << "\nDocument Tree:\n";
        validator.printTree();
    }
    
    return 0;
}
