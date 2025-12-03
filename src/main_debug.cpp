#include "Validator.h"
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

using namespace std;

string readFile(const string& filename) {
    cout << "Reading file: " << filename << endl;
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open file '" << filename << "'\n";
        exit(1);
    }
    
    stringstream buffer;
    buffer << file.rdbuf();
    string content = buffer.str();
    cout << "File read successfully. Size: " << content.size() << " bytes" << endl;
    return content;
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
    cout << "Tag Sentry Debug Mode" << endl;
    
    if (argc != 2) {
        cerr << "Usage: tag-sentry <file>\n";
        return 1;
    }
    
    string filename = argv[1];
    string content = readFile(filename);
    
    cout << "Creating validator..." << endl;
    Validator validator(content, false);
    
    cout << "Validating..." << endl;
    bool isValid = validator.validate();
    
    if (isValid) {
        cout << "Document is valid\n";
    } else {
        printErrors(validator.getErrors());
        return 1;
    }
    
    cout << "Done." << endl;
    return 0;
}
