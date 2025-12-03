#include "Lexer.h"
#include <cctype>
#include <algorithm>

using namespace std;

Lexer::Lexer(const string& input, bool isHTML) 
    : input(input), pos(0), line(1), column(1), isHTML(isHTML) {}

char Lexer::currentChar() const {
    if (pos >= input.size()) {
        return '\0';
    }
    return input[pos];
}

void Lexer::advance() {
    if (pos < input.size()) {
        if (input[pos] == '\n') {
            line++;
            column = 1;
        } else {
            column++;
        }
        pos++;
    }
}

void Lexer::retreat() {
    if (pos > 0) {
        pos--;
        if (input[pos] == '\n') {
            line--;
            // 回退到上一行的末尾
            size_t temp = pos;
            while (temp > 0 && input[temp-1] != '\n') {
                temp--;
            }
            column = pos - temp + 1;
        } else {
            column--;
        }
    }
}

void Lexer::skipWhitespace() {
    while (currentChar() != '\0' && isspace(currentChar())) {
        advance();
    }
}

bool Lexer::isAlpha(char c) const {
    return isalpha(c) || c == '_' || c == ':';
}

bool Lexer::isAlphaNum(char c) const {
    return isAlpha(c) || isdigit(c) || c == '-' || c == '.';
}

bool Lexer::isValidTagChar(char c) const {
    return isAlphaNum(c) || c == '-' || c == '_' || c == '.' || c == ':';
}

string Lexer::extractTagName() {
    string tagName;
    int startColumn = column;
    
    // 标签名称以字母、下划线或冒号开头
    if (!isAlpha(currentChar())) {
        return tagName;
    }
    
    // 提取标签名称字符
    while (currentChar() != '\0' && isValidTagChar(currentChar())) {
        tagName += currentChar();
        advance();
    }
    
    return tagName;
}

bool Lexer::isHtmlSelfClosingTag(const string& tagName) const {
    if (!isHTML) {
        return false;
    }
    
    string lowerTagName = tagName;
    transform(lowerTagName.begin(), lowerTagName.end(), lowerTagName.begin(), ::tolower);
    
    return find(htmlSelfClosingTags.begin(), htmlSelfClosingTags.end(), lowerTagName) != htmlSelfClosingTags.end();
}

Token Lexer::processTag() {
    Token token;
    token.line = line;
    token.column = column;
    
    advance(); // 跳过 '<'
    
    // 检查是否为结束标签
    if (currentChar() == '/') {
        advance();
        token.type = TokenType::END_TAG;
        token.value = extractTagName();
    } else {
        // 开始标签或自闭合标签
        string tagName = extractTagName();
        if (tagName.empty()) {
            // 无效标签，作为文本处理
            retreat();
            return processText();
        }
        
        // 跳过标签内部的属性和空格
        while (currentChar() != '\0' && currentChar() != '>' && currentChar() != '/') {
            advance();
        }
        
        // 检查是否为自闭合标签
        if (currentChar() == '/') {
            advance();
            token.type = TokenType::SELF_CLOSING_TAG;
            token.value = tagName;
        } else if (isHtmlSelfClosingTag(tagName)) {
            // HTML 自闭合标签
            token.type = TokenType::SELF_CLOSING_TAG;
            token.value = tagName;
        } else {
            token.type = TokenType::START_TAG;
            token.value = tagName;
        }
    }
    
    // 跳过直到标签结束
    while (currentChar() != '\0' && currentChar() != '>') {
        advance();
    }
    if (currentChar() == '>') {
        advance();
    }
    
    return token;
}

Token Lexer::processText() {
    Token token;
    token.type = TokenType::TEXT;
    token.line = line;
    token.column = column;
    
    // 提取文本内容，直到遇到 '<' 或文件结束
    while (currentChar() != '\0' && currentChar() != '<') {
        token.value += currentChar();
        advance();
    }
    
    return token;
}

Token Lexer::processComment() {
    Token token;
    token.type = TokenType::COMMENT;
    token.line = line;
    token.column = column;
    
    advance(); // 跳过 '!'  
    
    // 检查是否为注释 <!-- ... -->
    if (currentChar() == '-' && pos + 1 < input.size() && input[pos + 1] == '-') {
        advance(); advance(); // 跳过 '--'
        
        // 提取注释内容直到 '-->'
        while (pos + 2 < input.size() && !(currentChar() == '-' && input[pos + 1] == '-' && input[pos + 2] == '>')) {
            token.value += currentChar();
            advance();
        }
        
        // 跳过 '-->'
        if (pos + 2 < input.size()) {
            advance(); advance(); advance();
        }
    } else {
        // 不是注释，回退并作为文本处理
        retreat();
        return processText();
    }
    
    return token;
}

Token Lexer::processCDATA() {
    Token token;
    token.type = TokenType::CDATA;
    token.line = line;
    token.column = column;
    
    advance(); // 跳过 '!'  
    
    // 检查是否为 CDATA <![CDATA[ ... ]]>
    string cdataMarker = "[CDATA[";
    size_t markerPos = 0;
    
    while (currentChar() != '\0' && markerPos < cdataMarker.size()) {
        if (currentChar() == cdataMarker[markerPos]) {
            markerPos++;
        } else {
            // 不是 CDATA，回退并作为文本处理
            retreat();
            return processText();
        }
        advance();
    }
    
    if (markerPos != cdataMarker.size()) {
        // 不是 CDATA，回退并作为文本处理
        for (size_t i = 0; i < markerPos; i++) {
            retreat();
        }
        retreat();
        return processText();
    }
    
    // 提取 CDATA 内容直到 ]]>
    while (pos + 2 < input.size() && !(currentChar() == ']' && input[pos + 1] == ']' && input[pos + 2] == '>')) {
        token.value += currentChar();
        advance();
    }
    
    // 跳过 ]]>
    if (pos + 2 < input.size()) {
        advance(); advance(); advance();
    }
    
    return token;
}

Token Lexer::getNextToken() {
    skipWhitespace();
    
    char c = currentChar();
    
    if (c == '\0') {
        return {TokenType::EOF_TOKEN, "", line, column};
    }
    
    if (c == '<') {
        advance();
        
        if (currentChar() == '!') {
            // 可能是注释或 CDATA
            if (pos + 1 < input.size() && input[pos + 1] == '[') {
                return processCDATA();
            } else {
                return processComment();
            }
        } else {
            retreat();
            return processTag();
        }
    }
    
    return processText();
}

void Lexer::getPosition(int& line, int& column) const {
    line = this->line;
    column = this->column;
}
