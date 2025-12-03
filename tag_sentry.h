#ifndef TAG_SENTRY_H
#define TAG_SENTRY_H

#include <iostream>
#include <fstream>
#include <string>
#include <stack>
#include <vector>
#include <unordered_set>

// 解析模式枚举
enum class ParseMode {
    XML,
    HTML
};

// 标签类型枚举
enum class TagType {
    START_TAG,      // 开始标签：<tag>
    END_TAG,        // 结束标签：</tag>
    SELF_CLOSING_TAG, // 自闭合标签：<tag/>
    COMMENT,        // 注释：<!-- comment -->
    CDATA           // CDATA：<![CDATA[ content ]]>
};

// 标签信息结构体
struct TagInfo {
    std::string name;      // 标签名称（忽略大小写）
    TagType type;           // 标签类型
    int line_number;        // 标签所在行号
    int column_number;      // 标签所在列号
};

// 错误类型枚举
enum class ErrorType {
    UNMATCHED_TAG,          // 标签不匹配
    UNEXPECTED_END_TAG,     // 意外的结束标签
    MISSING_END_TAG,        // 缺少结束标签
    INVALID_TAG_FORMAT,      // 无效的标签格式
    UNKNOWN_ERROR             // 未知错误
};

// 错误信息结构体
struct ErrorInfo {
    ErrorType type;         // 错误类型
    std::string message;    // 错误消息
    int line_number;        // 错误所在行号
    int column_number;      // 错误所在列号
    std::string expected_tag; // 期望的标签
    std::string actual_tag;   // 实际的标签
};

// 词法分析器类
class Lexer {
public:
    Lexer(std::istream& input);
    
    // 获取下一个标签
    TagInfo getNextTag();
    
    // 检查是否还有更多标签
    bool hasMoreTags() const;
    
    // 获取当前行号
    int getCurrentLine() const;
    
    // 获取当前列号
    int getCurrentColumn() const;
    
private:
    // 扫描状态枚举
    enum class State {
        INITIAL,           // 初始状态
        START_TAG,         // 开始标签状态：<
        IN_TAG_NAME,       // 标签名称状态
        IN_END_TAG,        // 结束标签状态：</
        AFTER_TAG_NAME,    // 标签名称之后的状态
        SELF_CLOSING,      // 自闭合标签状态：/
        COMMENT_START,     // 注释开始：<!--
        IN_COMMENT,        // 注释内容状态
        COMMENT_END,       // 注释结束：-->
        CDATA_START,       // CDATA开始：<![CDATA[
        IN_CDATA,          // CDATA内容状态
        CDATA_END           // CDATA结束：]]>
    };
    
    // 从输入流中读取下一个字符
    char readNextChar();
    
    // 回退一个字符
    void unreadChar();
    
    // 重置标签信息
    void resetTagInfo();
    
    std::istream& input_;    // 输入流
    State current_state_;     // 当前状态
    TagInfo current_tag_;     // 当前标签信息
    int current_line_;         // 当前行号
    int current_column_;       // 当前列号
    char last_char_;           // 最后读取的字符
    bool has_unread_char_;     // 是否有回退的字符
};

// 验证器类
class Validator {
public:
    Validator(ParseMode mode = ParseMode::XML);
    
    // 验证输入流
    bool validate(std::istream& input, ErrorInfo& error_info);
    
    // 输出文档结构树
    void printDocumentTree() const;
    
    // 析构函数
    ~Validator();
    
private:
    // 文档节点结构体
    struct Node {
        std::string name;          // 节点名称
        std::vector<Node*> children; // 子节点列表
        
        Node(const std::string& name) : name(name) {}
        ~Node() {
            for (Node* child : children) {
                delete child;
            }
        }
    };
    
    // 检查标签是否为HTML空元素
    bool isHtmlVoidElement(const std::string& tag_name) const;
    
    // 输出节点树（递归）
    void printNode(const Node* node, int indent) const;
    
    ParseMode mode_;                     // 解析模式
    std::stack<std::string> tag_stack_; // 标签栈
    Node* root_node_;                     // 文档根节点
    Node* current_node_;                   // 当前节点
};

// 工具函数
std::string toLowerCase(const std::string& str);
std::string errorTypeToString(ErrorType type);

#endif // TAG_SENTRY_H