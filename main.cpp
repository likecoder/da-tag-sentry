#include "tag_sentry.h"
#include <iostream>
#include <fstream>
#include <string>

void printUsage() {
    std::cout << "Usage: tag_sentry [options] <input_file>" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -x, --xml      Parse as XML (default)" << std::endl;
    std::cout << "  -h, --html     Parse as HTML" << std::endl;
    std::cout << "  -t, --tree     Print document structure tree" << std::endl;
    std::cout << "  --help          Show this help message" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }
    
    ParseMode mode = ParseMode::XML;
    bool print_tree = false;
    std::string input_file;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-x" || arg == "--xml") {
            mode = ParseMode::XML;
        } else if (arg == "-h" || arg == "--html") {
            mode = ParseMode::HTML;
        } else if (arg == "-t" || arg == "--tree") {
            print_tree = true;
        } else if (arg == "--help") {
            printUsage();
            return 0;
        } else if (arg[0] == '-') {
            // 未知选项
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage();
            return 1;
        } else {
            // 输入文件
            input_file = arg;
        }
    }
    
    if (input_file.empty()) {
        std::cerr << "Input file not specified" << std::endl;
        printUsage();
        return 1;
    }
    
    // 打开输入文件
    std::ifstream file(input_file);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open input file " << input_file << std::endl;
        return 1;
    }
    
    // 创建验证器
    Validator validator(mode);
    ErrorInfo error_info;
    
    // 验证文件
    bool success = validator.validate(file, error_info);
    
    if (success) {
        std::cout << "✓ Validation passed! All tags are properly closed and matched." << std::endl;
        
        if (print_tree) {
            std::cout << std::endl;
            validator.printDocumentTree();
        }
        
        return 0;
    } else {
        std::cerr << "✗ Validation failed!" << std::endl;
        std::cerr << "Error Type: " << errorTypeToString(error_info.type) << std::endl;
        std::cerr << "Message: " << error_info.message << std::endl;
        std::cerr << "Location: Line " << error_info.line_number << ", Column " << error_info.column_number << std::endl;
        
        if (!error_info.expected_tag.empty()) {
            std::cerr << "Expected: </" << error_info.expected_tag << ">" << std::endl;
        }
        
        if (!error_info.actual_tag.empty()) {
            std::cerr << "Actual: </" << error_info.actual_tag << ">" << std::endl;
        }
        
        return 1;
    }
}