#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>

// 标签类型
enum class TokenType {
    START_TAG,    // 开始标签，如 <div>
    END_TAG,      // 结束标签，如 </div>
    SELF_CLOSING_TAG, // 自闭合标签，如 <img />
    TEXT,         // 文本内容
    COMMENT,      // 注释
    CDATA,        // CDATA 区域
    EOF_TOKEN     // 文件结束
};

// 词法单元结构
struct Token {
    TokenType type;
    std::string value;  // 标签名称或文本内容
    int line;           // 行号
    int column;         // 列号
};

// 词法分析器类
class Lexer {
private:
    std::string input;  // 输入字符串
    size_t pos;                // 当前位置
    int line;                  // 当前行号
    int column;                // 当前列号
    bool isHTML;               // 是否为 HTML 模式

    // HTML 自闭合标签白名单
    const std::vector<std::string> htmlSelfClosingTags = {
        "img", "br", "hr", "input", "link", "meta", "area",
        "base", "col", "command", "embed", "keygen", "param",
        "source", "track", "wbr"
    };

    // 获取当前字符
    char currentChar() const;
    
    // 前进到下一个字符
    void advance();
    
    // 后退一个字符
    void retreat();
    
    // 跳过空白字符
    void skipWhitespace();
    
    // 检查是否为字母或下划线
    bool isAlpha(char c) const;
    
    // 检查是否为字母、数字或下划线
    bool isAlphaNum(char c) const;
    
    // 检查是否为有效的标签名称字符
    bool isValidTagChar(char c) const;
    
    // 提取标签名称
    std::string extractTagName();
    
    // 处理标签内容
    Token processTag();
    
    // 处理文本内容
    Token processText();
    
    // 处理注释
    Token processComment();
    
    // 处理 CDATA
    Token processCDATA();
    
    // 检查是否为 HTML 自闭合标签
    bool isHtmlSelfClosingTag(const std::string& tagName) const;

public:
    // 构造函数
    Lexer(const std::string& input, bool isHTML = false);
    
    // 获取下一个词法单元
    Token getNextToken();
    
    // 获取当前位置信息
    void getPosition(int& line, int& column) const;
};

#endif // LEXER_H
