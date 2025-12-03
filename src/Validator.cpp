#include "Validator.h"
#include <iostream>
#include <algorithm>
#include <iomanip>

using namespace std;

Validator::Validator(const string& input, bool isHTML) 
    : lexer(input, isHTML), root(nullptr), caseSensitive(!isHTML), isHTML(isHTML) {}

Validator::~Validator() {
    cleanup();
}

Node* Validator::createNode(Node::Type type, const string& name, int line, int column) {
    return new Node(type, name, line, column);
}

bool Validator::tagsMatch(const string& tag1, const string& tag2) const {
    if (caseSensitive) {
        return tag1 == tag2;
    } else {
        string lowerTag1 = tag1;
        string lowerTag2 = tag2;
        transform(lowerTag1.begin(), lowerTag1.end(), lowerTag1.begin(), ::tolower);
        transform(lowerTag2.begin(), lowerTag2.end(), lowerTag2.begin(), ::tolower);
        return lowerTag1 == lowerTag2;
    }
}

void Validator::addError(Error::Type type, const string& message, int line, int column,
                       const string& expectedTag, const string& actualTag) {
    Error error;
    error.type = type;
    error.message = message;
    error.line = line;
    error.column = column;
    error.expectedTag = expectedTag;
    error.actualTag = actualTag;
    errors.push_back(error);
}

void Validator::processStartTag(const Token& token) {
    Node* node = createNode(Node::TAG_NODE, token.value, token.line, token.column);
    
    if (root == nullptr) {
        root = node;
    } else if (!tagStack.empty()) {
        tagStack.top()->children.push_back(node);
    } else {
        // 多个根节点，添加错误
        addError(Error::INVALID_TAG, "Multiple root elements not allowed", token.line, token.column);
        delete node;
        return;
    }
    
    tagStack.push(node);
}

void Validator::processEndTag(const Token& token) {
    if (tagStack.empty()) {
        // 没有匹配的开始标签
        addError(Error::UNEXPECTED_END_TAG, "Unexpected closing tag", token.line, token.column,
                "", token.value);
        return;
    }
    
    Node* topNode = tagStack.top();
    
    if (tagsMatch(topNode->name, token.value)) {
        // 标签匹配，弹出栈
        tagStack.pop();
    } else {
        // 标签不匹配
        addError(Error::MISMATCHED_TAG, "Mismatched closing tag", token.line, token.column,
                topNode->name, token.value);
    }
}

void Validator::processSelfClosingTag(const Token& token) {
    Node* node = createNode(Node::TAG_NODE, token.value, token.line, token.column);
    
    if (root == nullptr) {
        root = node;
    } else if (!tagStack.empty()) {
        tagStack.top()->children.push_back(node);
    } else {
        // 多个根节点，添加错误
        addError(Error::INVALID_TAG, "Multiple root elements not allowed", token.line, token.column);
        delete node;
        return;
    }
}

void Validator::processText(const Token& token) {
    // 跳过空文本
    string trimmed = token.value;
    trimmed.erase(remove_if(trimmed.begin(), trimmed.end(), ::isspace), trimmed.end());
    if (trimmed.empty()) {
        return;
    }
    
    Node* node = createNode(Node::TEXT_NODE, token.value, token.line, token.column);
    
    if (!tagStack.empty()) {
        tagStack.top()->children.push_back(node);
    } else {
        // 文本节点不在任何标签内，添加错误
        addError(Error::INVALID_TAG, "Text outside root element", token.line, token.column);
        delete node;
    }
}

void Validator::processComment(const Token& token) {
    Node* node = createNode(Node::COMMENT_NODE, token.value, token.line, token.column);
    
    if (root == nullptr) {
        root = node;
    } else if (!tagStack.empty()) {
        tagStack.top()->children.push_back(node);
    } else {
        // 注释节点不在任何标签内，添加错误
        addError(Error::INVALID_TAG, "Comment outside root element", token.line, token.column);
        delete node;
    }
}

void Validator::processCDATA(const Token& token) {
    Node* node = createNode(Node::CDATA_NODE, token.value, token.line, token.column);
    
    if (!tagStack.empty()) {
        tagStack.top()->children.push_back(node);
    } else {
        // CDATA 节点不在任何标签内，添加错误
        addError(Error::INVALID_TAG, "CDATA outside root element", token.line, token.column);
        delete node;
    }
}

bool Validator::validate() {
    Token token;
    
    while (true) {
        token = lexer.getNextToken();
        
        if (token.type == TokenType::EOF_TOKEN) {
            break;
        }
        
        switch (token.type) {
            case TokenType::START_TAG:
                processStartTag(token);
                break;
            case TokenType::END_TAG:
                processEndTag(token);
                break;
            case TokenType::SELF_CLOSING_TAG:
                processSelfClosingTag(token);
                break;
            case TokenType::TEXT:
                processText(token);
                break;
            case TokenType::COMMENT:
                processComment(token);
                break;
            case TokenType::CDATA:
                processCDATA(token);
                break;
            default:
                break;
        }
        
        // 如果有错误，停止解析
        if (!errors.empty()) {
            break;
        }
    }
    
    // 检查是否有未闭合的标签
    if (errors.empty() && !tagStack.empty()) {
        Node* topNode = tagStack.top();
        addError(Error::UNEXPECTED_EOF, "Unexpected end of file, unclosed tag", 
                topNode->line, topNode->column, topNode->name, "");
    }
    
    return errors.empty();
}

void Validator::printTreeRecursive(const Node* node, int indent) const {
    if (node == nullptr) {
        return;
    }
    
    // 打印缩进
    cout << setw(indent * 2) << "";
    
    switch (node->type) {
        case Node::TAG_NODE:
            cout << "<" << node->name << ">";
            if (node->children.empty()) {
                cout << " (empty)";
            }
            break;
        case Node::TEXT_NODE:
            cout << "[TEXT]: " << node->name;
            break;
        case Node::COMMENT_NODE:
            cout << "[COMMENT]: " << node->name;
            break;
        case Node::CDATA_NODE:
            cout << "[CDATA]: " << node->name;
            break;
    }
    
    cout << " (line: " << node->line << ", column: " << node->column << ")" << endl;
    
    // 递归打印子节点
    for (const Node* child : node->children) {
        printTreeRecursive(child, indent + 1);
    }
    
    // 如果是标签节点且不是自闭合标签，打印结束标签
    if (node->type == Node::TAG_NODE) {
        // 检查是否为自闭合标签（在 HTML 模式下）
        bool isSelfClosing = false;
        if (isHTML) {
            string lowerName = node->name;
            transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
            const vector<string> htmlSelfClosingTags = {
                "img", "br", "hr", "input", "link", "meta", "area",
                "base", "col", "command", "embed", "keygen", "param",
                "source", "track", "wbr"
            };
            isSelfClosing = find(htmlSelfClosingTags.begin(), htmlSelfClosingTags.end(), lowerName) != htmlSelfClosingTags.end();
        }
        
        if (!isSelfClosing) {
            cout << setw(indent * 2) << "" << "</" << node->name << ">" << endl;
        }
    }
}

void Validator::printTree() const {
    if (root == nullptr) {
        cout << "Empty document" << endl;
        return;
    }
    
    printTreeRecursive(root, 0);
}

const Node* Validator::getRoot() const {
    return root;
}

const vector<Error>& Validator::getErrors() const {
    return errors;
}

bool Validator::hasErrors() const {
    return !errors.empty();
}

void Validator::cleanup() {
    delete root;
    root = nullptr;
    
    // 清空栈
    while (!tagStack.empty()) {
        tagStack.pop();
    }
    
    errors.clear();
}