#include <iostream>
#include <fstream>
#include <string>
#include <stack>
#include <vector>
#include <set>
#include <stdexcept>

using namespace std;

// 词法分析器类
class Lexer {
public:
    Lexer(const string& filename) : line(1), col(1) {
        file.open(filename);
        if (!file.is_open()) {
            throw runtime_error("无法打开文件: " + filename);
        }
    }

    ~Lexer() {
        file.close();
    }

    // 标签类型
    enum TokenType {
        START_TAG,    // 开始标签 <tag>
        END_TAG,      // 结束标签 </tag>
        SELF_CLOSING_TAG,  // 自闭合标签 <tag/>
        TEXT,         // 文本内容
        COMMENT,      // 注释 <!-- ... -->
        CDATA,        // CDATA区域 <![CDATA[...]]>
        EOF_TOKEN     // 文件结束
    };

    // Token结构体
    struct Token {
        TokenType type;
        string content;
        int line;
        int col;
    };

    // 获取下一个Token
    Token nextToken() {
        char c;
        while (file.get(c)) {
            updatePosition(c);

            if (c == '<') {
                char next = file.peek();
                if (next == '!') {
                    file.get(c); // 读取 !
                    updatePosition(c);
                    next = file.peek();
                    if (next == '-') {
                        return parseComment();
                    } else if (next == '[') {
                        file.get(c); // 读取 [
                        updatePosition(c);
                        string cdataStart;
                        for (int i = 0; i < 6; i++) {
                            file.get(c);
                            updatePosition(c);
                            cdataStart += c;
                        }
                        if (cdataStart == "CDATA[") {
                            return parseCDATA();
                        }
                    }
                } else if (next == '/') {
                    return parseEndTag();
                } else {
                    return parseStartTag();
                }
            } else {
                // 文本内容
                string text;
                text += c;
                while (file.peek() != '<' && file.peek() != EOF) {
                    file.get(c);
                    updatePosition(c);
                    text += c;
                }
                return {TEXT, text, line, col};
            }
        }
        return {EOF_TOKEN, "", line, col};
    }

private:
    ifstream file;
    int line;
    int col;

    void updatePosition(char c) {
        if (c == '\n') {
            line++;
            col = 1;
        } else if (c == '\t') {
            col += 4;
        } else {
            col++;
        }
    }

    Token parseStartTag() {
        char c;
        string tagName;

        // 跳过空格
        while (isspace(file.peek())) {
            file.get(c);
            updatePosition(c);
        }

        // 读取标签名
        while (file.peek() != '>' && file.peek() != '/' && !isspace(file.peek()) && file.peek() != EOF) {
            file.get(c);
            updatePosition(c);
            tagName += c;
        }

        // 跳过属性
        while (file.peek() != '>' && file.peek() != '/' && file.peek() != EOF) {
            file.get(c);
            updatePosition(c);
        }

        // 检查是否是自闭合标签
        if (file.peek() == '/') {
            file.get(c); // 读取 /
            updatePosition(c);
            file.get(c); // 读取 >
            updatePosition(c);
            return {SELF_CLOSING_TAG, tagName, line, col};
        } else {
            file.get(c); // 读取 >
            updatePosition(c);
            return {START_TAG, tagName, line, col};
        }
    }

    Token parseEndTag() {
        char c;
        string tagName;

        file.get(c); // 读取 /
        updatePosition(c);

        // 跳过空格
        while (isspace(file.peek())) {
            file.get(c);
            updatePosition(c);
        }

        // 读取标签名
        while (file.peek() != '>' && !isspace(file.peek()) && file.peek() != EOF) {
            file.get(c);
            updatePosition(c);
            tagName += c;
        }

        // 跳过剩余内容
        while (file.peek() != '>' && file.peek() != EOF) {
            file.get(c);
            updatePosition(c);
        }

        file.get(c); // 读取 >
        updatePosition(c);

        return {END_TAG, tagName, line, col};
    }

    Token parseComment() {
        char c;
        string comment;
        int hyphenCount = 0;

        comment += "<!--";

        while (file.get(c)) {
            updatePosition(c);
            comment += c;

            if (c == '-') {
                hyphenCount++;
                if (hyphenCount >= 2 && file.peek() == '>') {
                    file.get(c);
                    updatePosition(c);
                    comment += c;
                    break;
                }
            } else {
                hyphenCount = 0;
            }
        }

        return {COMMENT, comment, line, col};
    }

    Token parseCDATA() {
        char c;
        string cdata;
        int bracketCount = 0;

        cdata += "<![CDATA[";

        while (file.get(c)) {
            updatePosition(c);
            cdata += c;

            if (c == ']') {
                bracketCount++;
                if (bracketCount >= 2 && file.peek() == '>') {
                    file.get(c);
                    updatePosition(c);
                    cdata += c;
                    break;
                }
            } else {
                bracketCount = 0;
            }
        }

        return {CDATA, cdata, line, col};
    }
};

// 验证器类
class Validator {
public:
    enum Mode {
        XML_MODE,
        HTML_MODE
    };

    Validator(Mode mode = XML_MODE) : currentMode(mode), currentIndent(0) {
        // HTML空元素白名单
        htmlVoidElements.insert("br");
        htmlVoidElements.insert("img");
        htmlVoidElements.insert("input");
        htmlVoidElements.insert("meta");
        htmlVoidElements.insert("link");
        htmlVoidElements.insert("hr");
        htmlVoidElements.insert("area");
        htmlVoidElements.insert("base");
        htmlVoidElements.insert("col");
        htmlVoidElements.insert("command");
        htmlVoidElements.insert("embed");
        htmlVoidElements.insert("keygen");
        htmlVoidElements.insert("param");
        htmlVoidElements.insert("source");
        htmlVoidElements.insert("track");
        htmlVoidElements.insert("wbr");
    }

    // 验证文件
    bool validate(const string& filename) {
        try {
            Lexer lexer(filename);
            Lexer::Token token;

            cout << "文档结构树:" << endl;

            while ((token = lexer.nextToken()).type != Lexer::EOF_TOKEN) {
                switch (token.type) {
                    case Lexer::START_TAG:
                        handleStartTag(token);
                        break;
                    case Lexer::END_TAG:
                        handleEndTag(token);
                        break;
                    case Lexer::SELF_CLOSING_TAG:
                        handleSelfClosingTag(token);
                        break;
                    case Lexer::TEXT:
                        // 忽略空白文本
                        if (!token.content.empty() && token.content.find_first_not_of(" \t\n\r") != string::npos) {
                            printText(token.content);
                        }
                        break;
                    case Lexer::COMMENT:
                        printComment(token.content);
                        break;
                    case Lexer::CDATA:
                        printCDATA(token.content);
                        break;
                    default:
                        break;
                }
            }

            // 检查是否有未闭合的标签
            if (!tagStack.empty()) {
                string expectedTag = tagStack.top();
                throw runtime_error("文件结束时发现未闭合的标签: <" + expectedTag + ">，位于第" + to_string(token.line) + "行，第" + to_string(token.col) + "列");
            }

            cout << "\n✓ 文档验证通过！" << endl;
            return true;

        } catch (const exception& e) {
            cout << "\n✗ 验证失败: " << e.what() << endl;
            return false;
        }
    }

private:
    Mode currentMode;
    stack<string> tagStack;
    set<string> htmlVoidElements;
    int currentIndent;

    void handleStartTag(const Lexer::Token& token) {
        string tagName = token.content;

        // HTML模式下检查是否为空元素
        if (currentMode == HTML_MODE && htmlVoidElements.count(tagName)) {
            printTag("<" + tagName + "/>", true);
            return;
        }

        tagStack.push(tagName);
        printTag("<" + tagName + ">", false);
        currentIndent++;
    }

    void handleEndTag(const Lexer::Token& token) {
        string tagName = token.content;

        if (tagStack.empty()) {
            throw runtime_error("发现多余的结束标签: </" + tagName + ">，位于第" + to_string(token.line) + "行，第" + to_string(token.col) + "列");
        }

        string expectedTag = tagStack.top();
        if (tagName != expectedTag) {
            throw runtime_error("标签不匹配: 期望 </" + expectedTag + ">，但实际遇到 </" + tagName + ">，位于第" + to_string(token.line) + "行，第" + to_string(token.col) + "列");
        }

        currentIndent--;
        printTag("</" + tagName + ">", false);
        tagStack.pop();
    }

    void handleSelfClosingTag(const Lexer::Token& token) {
        string tagName = token.content;
        printTag("<" + tagName + "/>", true);
    }

    void printTag(const string& tag, bool isSelfClosing) {
        for (int i = 0; i < currentIndent; i++) {
            cout << "  ";
        }
        cout << tag << endl;
    }

    void printText(const string& text) {
        for (int i = 0; i < currentIndent; i++) {
            cout << "  ";
        }
        // 截断长文本
        string displayText = text;
        if (displayText.length() > 50) {
            displayText = displayText.substr(0, 47) + "...";
        }
        // 替换换行符
        size_t pos = 0;
        while ((pos = displayText.find('\n', pos)) != string::npos) {
            displayText.replace(pos, 1, "\\n");
            pos += 2;
        }
        cout << "[文本]: " << displayText << endl;
    }

    void printComment(const string& comment) {
        for (int i = 0; i < currentIndent; i++) {
            cout << "  ";
        }
        cout << "[注释]: <!--...-->" << endl;
    }

    void printCDATA(const string& cdata) {
        for (int i = 0; i < currentIndent; i++) {
            cout << "  ";
        }
        cout << "[CDATA]: <![CDATA[...]]>" << endl;
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "用法: " << argv[0] << " <文件名> [模式]" << endl;
        cout << "模式: xml (默认) 或 html" << endl;
        return 1;
    }

    string filename = argv[1];
    Validator::Mode mode = Validator::XML_MODE;

    if (argc >= 3) {
        string modeStr = argv[2];
        if (modeStr == "html") {
            mode = Validator::HTML_MODE;
        } else if (modeStr != "xml") {
            cout << "无效的模式: " << modeStr << endl;
            cout << "使用 'xml' 或 'html'" << endl;
            return 1;
        }
    }

    Validator validator(mode);
    bool result = validator.validate(filename);

    return result ? 0 : 1;
}
