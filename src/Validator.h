#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "Lexer.h"
#include <stack>
#include <vector>
#include <string>

// 错误信息结构
struct Error {
    enum Type {
        MISMATCHED_TAG,
        UNEXPECTED_END_TAG,
        UNEXPECTED_EOF,
        INVALID_TAG
    };
    
    Type type;
    std::string message;
    int line;
    int column;
    std::string expectedTag;   // 期望的标签
    std::string actualTag;     // 实际的标签
};

// 节点结构，用于构建文档树
struct Node {
    enum Type {
        TAG_NODE,
        TEXT_NODE,
        COMMENT_NODE,
        CDATA_NODE
    };
    
    Type type;
    std::string name;          // 标签名称或文本内容
    std::vector<Node*> children; // 子节点
    int line;                  // 行号
    int column;                // 列号
    
    Node(Type type, const std::string& name, int line, int column)
        : type(type), name(name), line(line), column(column) {}
    
    ~Node() {
        for (Node* child : children) {
            delete child;
        }
    }
};

// 验证器类
class Validator {
private:
    Lexer lexer;
    std::stack<Node*> tagStack;  // 标签栈，用于追踪嵌套关系
    Node* root;                  // 文档根节点
    std::vector<Error> errors;   // 错误列表
    bool caseSensitive;          // 是否区分大小写（XML 区分，HTML 不区分）
    bool isHTML;                 // 是否为 HTML 模式
    
    // 创建新节点
    Node* createNode(Node::Type type, const std::string& name, int line, int column);
    
    // 处理开始标签
    void processStartTag(const Token& token);
    
    // 处理结束标签
    void processEndTag(const Token& token);
    
    // 处理自闭合标签
    void processSelfClosingTag(const Token& token);
    
    // 处理文本节点
    void processText(const Token& token);
    
    // 处理注释节点
    void processComment(const Token& token);
    
    // 处理 CDATA 节点
    void processCDATA(const Token& token);
    
    // 检查标签是否匹配
    bool tagsMatch(const std::string& tag1, const std::string& tag2) const;
    
    // 添加错误
    void addError(Error::Type type, const std::string& message, int line, int column,
                  const std::string& expectedTag = "", const std::string& actualTag = "");
    
    // 递归打印树结构
    void printTreeRecursive(const Node* node, int indent) const;
    
    // 清理资源
    void cleanup();

public:
    // 构造函数
    Validator(const std::string& input, bool isHTML = false);
    
    // 析构函数
    ~Validator();
    
    // 执行验证
    bool validate();
    
    // 获取错误列表
    const std::vector<Error>& getErrors() const;
    
    // 打印文档树
    void printTree() const;
    
    // 获取根节点
    const Node* getRoot() const;
    
    // 检查是否有错误
    bool hasErrors() const;
};

#endif // VALIDATOR_H
