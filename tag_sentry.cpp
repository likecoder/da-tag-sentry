#include "tag_sentry.h"
#include <algorithm>
#include <cctype>

// 工具函数实现
std::string toLowerCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::string errorTypeToString(ErrorType type) {
    switch (type) {
        case ErrorType::UNMATCHED_TAG:
            return "Unmatched Tag";
        case ErrorType::UNEXPECTED_END_TAG:
            return "Unexpected End Tag";
        case ErrorType::MISSING_END_TAG:
            return "Missing End Tag";
        case ErrorType::INVALID_TAG_FORMAT:
            return "Invalid Tag Format";
        default:
            return "Unknown Error";
    }
}

// Lexer类实现
Lexer::Lexer(std::istream& input) 
    : input_(input), 
      current_state_(State::INITIAL), 
      current_line_(1), 
      current_column_(1), 
      last_char_('\0'), 
      has_unread_char_(false) {
    resetTagInfo();
}

TagInfo Lexer::getNextTag() {
    resetTagInfo();
    
    while (true) {
        char c = readNextChar();
        
        switch (current_state_) {
            case State::INITIAL:
                if (c == '<') {
                    current_state_ = State::START_TAG;
                    current_tag_.line_number = current_line_;
                    current_tag_.column_number = current_column_;
                } else if (c == '\n') {
                    current_line_++;
                    current_column_ = 1;
                }
                break;
                
            case State::START_TAG:
                if (c == '/') {
                    current_state_ = State::IN_END_TAG;
                    current_tag_.type = TagType::END_TAG;
                } else if (c == '!') {
                    // 可能是注释或CDATA
                    char next_c = readNextChar();
                    if (next_c == '-') {
                        char next_next_c = readNextChar();
                        if (next_next_c == '-') {
                            // 注释开始 <!--
                            current_state_ = State::IN_COMMENT;
                            current_tag_.type = TagType::COMMENT;
                        } else {
                            unreadChar();
                            unreadChar();
                            current_state_ = State::IN_TAG_NAME;
                        }
                    } else if (next_c == '[') {
                        std::string cdata_start;
                        cdata_start += '[';
                        
                        for (int i = 0; i < 6; i++) {
                            cdata_start += readNextChar();
                        }
                        
                        if (cdata_start == "[CDATA[") {
                            // CDATA开始 <![CDATA[
                            current_state_ = State::IN_CDATA;
                            current_tag_.type = TagType::CDATA;
                        } else {
                            // 不是CDATA，回退所有字符
                            for (int i = 0; i < 6; i++) {
                                unreadChar();
                            }
                            unreadChar();
                            current_state_ = State::IN_TAG_NAME;
                        }
                    } else {
                        unreadChar();
                        current_state_ = State::IN_TAG_NAME;
                    }
                } else if (std::isalpha(c) || c == '_' || c == ':') {
                    current_tag_.name += c;
                    current_state_ = State::IN_TAG_NAME;
                } else if (c == '?') {
                    // XML声明，跳过
                    while (c != '>' && !input_.eof()) {
                        c = readNextChar();
                    }
                    current_state_ = State::INITIAL;
                }
                break;
                
            case State::IN_END_TAG:
                if (std::isalpha(c) || c == '_' || c == ':') {
                    current_tag_.name += c;
                    current_state_ = State::IN_TAG_NAME;
                }
                break;
                
            case State::IN_TAG_NAME:
                if (std::isalnum(c) || c == '_' || c == ':' || c == '-') {
                    current_tag_.name += c;
                } else if (c == '>') {
                    // 标签结束
                    if (current_tag_.type == TagType::END_TAG) {
                        // 结束标签处理完成
                    } else {
                        current_tag_.type = TagType::START_TAG;
                    }
                    current_state_ = State::INITIAL;
                    return current_tag_;
                } else if (c == '/') {
                    // 可能是自闭合标签
                    char next_c = readNextChar();
                    if (next_c == '>') {
                        current_tag_.type = TagType::SELF_CLOSING_TAG;
                        current_state_ = State::INITIAL;
                        return current_tag_;
                    } else {
                        unreadChar();
                        // 不是自闭合标签，继续处理
                    }
                } else if (std::isspace(c)) {
                    // 跳过标签内的空格和属性
                    while (c != '>' && c != '/' && !input_.eof()) {
                        c = readNextChar();
                        if (c == '>' || c == '/') {
                            unreadChar();
                            break;
                        }
                    }
                }
                break;
                
            case State::IN_COMMENT:
                if (c == '-') {
                    char next_c = readNextChar();
                    if (next_c == '-') {
                        char end_c = readNextChar();
                        if (end_c == '>') {
                            // 注释结束
                            current_state_ = State::INITIAL;
                            return current_tag_;
                        } else {
                            unreadChar();
                        }
                    } else {
                        unreadChar();
                    }
                }
                // 注释内容，忽略
                break;
                
            case State::IN_CDATA:
                if (c == ']') {
                    char next_c = readNextChar();
                    if (next_c == ']') {
                        char end_c = readNextChar();
                        if (end_c == '>') {
                            // CDATA结束
                            current_state_ = State::INITIAL;
                            return current_tag_;
                        } else {
                            unreadChar();
                        }
                    } else {
                        unreadChar();
                    }
                }
                // CDATA内容，忽略
                break;
        }
        
        if (input_.eof()) {
            break;
        }
    }
    
    // 到达输入结束
    current_tag_.name = "";
    return current_tag_;
}

bool Lexer::hasMoreTags() const {
    return !input_.eof();
}

int Lexer::getCurrentLine() const {
    return current_line_;
}

int Lexer::getCurrentColumn() const {
    return current_column_;
}

char Lexer::readNextChar() {
    if (has_unread_char_) {
        has_unread_char_ = false;
        current_column_++;
        return last_char_;
    }
    
    char c = input_.get();
    last_char_ = c;
    
    if (c != '\n') {
        current_column_++;
    }
    
    return c;
}

void Lexer::unreadChar() {
    has_unread_char_ = true;
    if (last_char_ != '\n') {
        current_column_--;
    }
    input_.unget();
}

void Lexer::resetTagInfo() {
    current_tag_.name = "";
    current_tag_.type = TagType::START_TAG;
    current_tag_.line_number = 0;
    current_tag_.column_number = 0;
}

// Validator类实现
Validator::Validator(ParseMode mode) 
    : mode_(mode), 
      root_node_(nullptr), 
      current_node_(nullptr) {
}

bool Validator::validate(std::istream& input, ErrorInfo& error_info) {
    Lexer lexer(input);
    tag_stack_ = std::stack<std::string>();
    
    // 重置文档树
    delete root_node_;
    root_node_ = nullptr;
    current_node_ = nullptr;
    
    while (lexer.hasMoreTags()) {
        TagInfo tag = lexer.getNextTag();
        
        if (tag.name.empty() && tag.type == TagType::START_TAG) {
            // 到达输入结束
            break;
        }
        
        if (tag.type == TagType::COMMENT || tag.type == TagType::CDATA) {
            // 忽略注释和CDATA
            continue;
        }
        
        std::string tag_name_lower = toLowerCase(tag.name);
        
        if (tag.type == TagType::START_TAG) {
            // 开始标签
            tag_stack_.push(tag_name_lower);
            
            // 构建文档树
            Node* new_node = new Node(tag.name);
            if (root_node_ == nullptr) {
                root_node_ = new_node;
            } else if (current_node_ != nullptr) {
                current_node_->children.push_back(new_node);
            }
            current_node_ = new_node;
            
            // 检查是否为HTML空元素
            if (mode_ == ParseMode::HTML && isHtmlVoidElement(tag_name_lower)) {
                // HTML空元素不需要闭合，直接弹出栈
                tag_stack_.pop();
                current_node_ = nullptr;
                
                // 寻找父节点
                std::stack<std::string> temp_stack = tag_stack_;
                Node* parent_node = root_node_;
                
                if (temp_stack.empty()) {
                    current_node_ = nullptr;
                } else {
                    temp_stack.pop(); // 弹出当前节点
                    
                    while (!temp_stack.empty()) {
                        std::string parent_name = temp_stack.top();
                        temp_stack.pop();
                        
                        for (Node* child : parent_node->children) {
                            if (toLowerCase(child->name) == parent_name) {
                                parent_node = child;
                                break;
                            }
                        }
                    }
                    
                    current_node_ = parent_node;
                }
            }
        } else if (tag.type == TagType::END_TAG) {
            // 结束标签
            if (tag_stack_.empty()) {
                // 栈为空，意外的结束标签
                error_info.type = ErrorType::UNEXPECTED_END_TAG;
                error_info.message = "Unexpected end tag encountered";
                error_info.line_number = tag.line_number;
                error_info.column_number = tag.column_number;
                error_info.expected_tag = "";
                error_info.actual_tag = tag.name;
                return false;
            }
            
            std::string top_tag = tag_stack_.top();
            if (top_tag != tag_name_lower) {
                // 标签不匹配
                error_info.type = ErrorType::UNMATCHED_TAG;
                error_info.message = "Tag mismatch error";
                error_info.line_number = tag.line_number;
                error_info.column_number = tag.column_number;
                error_info.expected_tag = tag_stack_.top();
                error_info.actual_tag = tag.name;
                return false;
            }
            
            // 标签匹配，弹出栈
            tag_stack_.pop();
            
            // 更新文档树当前节点为父节点
            if (tag_stack_.empty()) {
                current_node_ = nullptr;
            } else {
                // 寻找父节点
                std::stack<std::string> temp_stack = tag_stack_;
                Node* parent_node = root_node_;
                
                temp_stack.pop(); // 弹出当前节点的父节点？不，temp_stack现在包含的是从根到父节点的路径
                
                while (!temp_stack.empty()) {
                    std::string parent_name = temp_stack.top();
                    temp_stack.pop();
                    
                    for (Node* child : parent_node->children) {
                        if (toLowerCase(child->name) == parent_name) {
                            parent_node = child;
                            break;
                        }
                    }
                }
                
                current_node_ = parent_node;
            }
        } else if (tag.type == TagType::SELF_CLOSING_TAG) {
            // 自闭合标签（仅XML模式）
            if (mode_ == ParseMode::XML) {
                // XML自闭合标签不需要闭合，不压入栈
                
                // 构建文档树
                Node* new_node = new Node(tag.name + "/");
                if (root_node_ == nullptr) {
                    root_node_ = new_node;
                } else if (current_node_ != nullptr) {
                    current_node_->children.push_back(new_node);
                }
            } else {
                // HTML模式不支持自闭合标签，视为开始标签
                tag_stack_.push(tag_name_lower);
                
                // 构建文档树
                Node* new_node = new Node(tag.name);
                if (root_node_ == nullptr) {
                    root_node_ = new_node;
                } else if (current_node_ != nullptr) {
                    current_node_->children.push_back(new_node);
                }
                current_node_ = new_node;
            }
        }
    }
    
    // 检查是否有未闭合的标签
    if (!tag_stack_.empty()) {
        error_info.type = ErrorType::MISSING_END_TAG;
        error_info.message = "Missing end tag for the last opened tag";
        error_info.line_number = lexer.getCurrentLine();
        error_info.column_number = lexer.getCurrentColumn();
        error_info.expected_tag = tag_stack_.top();
        error_info.actual_tag = "";
        return false;
    }
    
    // 验证通过
    return true;
}

void Validator::printDocumentTree() const {
    if (root_node_ == nullptr) {
        std::cout << "Document is empty" << std::endl;
        return;
    }
    
    std::cout << "Document Structure:" << std::endl;
    printNode(root_node_, 0);
}

bool Validator::isHtmlVoidElement(const std::string& tag_name) const {
    // HTML空元素白名单
    static const std::unordered_set<std::string> void_elements = {
        "area", "base", "br", "col", "embed", "hr", "img", 
        "input", "link", "meta", "param", "source", "track", "wbr"
    };
    
    return void_elements.find(tag_name) != void_elements.end();
}

void Validator::printNode(const Node* node, int indent) const {
    if (node == nullptr) {
        return;
    }
    
    // 输出缩进
    for (int i = 0; i < indent; i++) {
        std::cout << "  ";
    }
    
    // 输出节点名称
    std::cout << node->name << std::endl;
    
    // 递归输出子节点
    for (const Node* child : node->children) {
        printNode(child, indent + 1);
    }
}

// 验证器析构函数
Validator::~Validator() {
    delete root_node_;
}
