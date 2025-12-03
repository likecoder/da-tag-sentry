# TagSentry - XML与HTML标签匹配检查器

TagSentry 是一个使用 C++ 编写的 XML 与 HTML 标签匹配检查器，它能够对输入的源文件进行解析，验证标签的闭合完整性，并以树状结构展示文档层次。

## 功能特性

### 核心功能
1. **标签匹配验证**：利用栈数据结构追踪标签的嵌套关系，验证标签是否正确闭合。
2. **词法分析**：采用状态机和字符流扫描的方式进行词法分析，不依赖正则表达式。
3. **文档结构可视化**：在校验通过后，根据标签的嵌套层级在控制台输出带有缩进的树形结构。

### 语法细节处理
1. **XML模式**：支持以斜杠结尾的自闭合标签（如 `<br/>`）。
2. **HTML模式**：内置一个白名单来自动放过如 `img` 或 `br` 等无需闭合的空元素。
3. **注释和CDATA**：能够识别并跳过代码中的注释块（如 `<!-- comment -->`）与 CDATA 区域（如 `<![CDATA[ content ]]>`），防止误判。

### 错误诊断
1. **精确的错误定位**：在读取文件时实时记录当前的行号与列号。
2. **详细的错误报告**：一旦发现标签不匹配或缺失闭合标签的情况，立即停止解析并输出详细的错误报告，报告中包含出错的具体位置以及期望遇到的标签与实际遇到的标签。

## 项目结构

```
.
├── CMakeLists.txt          # CMake 配置文件
├── main.cpp                 # 主函数，实现命令行接口
├── tag_sentry.h             # 所有类和结构体的定义
├── tag_sentry.cpp           # 所有类和函数的实现
└── README.md                # 项目说明文档
```

## 编译和安装

### 编译
1. 创建一个构建目录：
   ```bash
   mkdir build
   cd build
   ```

2. 运行 CMake 配置项目：
   ```bash
   cmake ..
   ```

3. 编译项目：
   ```bash
   make
   ```

### 安装
编译完成后，可以使用以下命令安装 TagSentry：

```bash
make install
```

默认情况下，TagSentry 将安装到 `/usr/local/bin` 目录下。

## 使用方法

### 命令行参数

TagSentry 支持以下命令行参数：

- `-x, --xml`：以 XML 模式解析文件（默认）。
- `-h, --html`：以 HTML 模式解析文件。
- `-t, --tree`：在校验通过后，输出文档结构树。
- `--help`：显示帮助信息。

### 基本用法

1. 验证 XML 文件：
   ```bash
   tag_sentry input.xml
   ```

2. 验证 HTML 文件：
   ```bash
   tag_sentry --html input.html
   ```

3. 验证 XML 文件并输出文档结构树：
   ```bash
   tag_sentry --xml --tree input.xml
   ```

### 示例输出

#### 验证通过
```
✓ Validation passed! All tags are properly closed and matched.

Document Structure:
html
  head
    title
  body
    h1
    p
    br
    img
```

#### 验证失败
```
✗ Validation failed!
Error Type: Unmatched Tag
Message: Tag mismatch error
Location: Line 10, Column 5
Expected: </p>
Actual: </div>
```

## 设计思路

### 模块化设计
TagSentry 采用模块化思想设计代码，主要分为以下几个模块：

1. **词法分析器 (Lexer)**：负责从字符流中提取标签符号，识别标签类型（开始标签、结束标签、自闭合标签、注释、CDATA）。

2. **验证器 (Validator)**：负责核心的逻辑判断，利用栈数据结构追踪标签的嵌套关系，验证标签是否正确闭合，并构建文档结构树。

3. **命令行接口 (main)**：负责解析命令行参数，打开输入文件，调用验证器进行验证，并输出结果。

### 词法分析
词法分析器采用状态机的方式进行字符流扫描，主要包含以下状态：

- `INITIAL`：初始状态
- `START_TAG`：开始标签状态（遇到 `<` 时进入）
- `IN_TAG_NAME`：标签名称状态
- `IN_END_TAG`：结束标签状态（遇到 `</` 时进入）
- `AFTER_TAG_NAME`：标签名称之后的状态
- `SELF_CLOSING`：自闭合标签状态（遇到 `/` 时进入）
- `COMMENT_START`：注释开始状态（遇到 `<!--` 时进入）
- `IN_COMMENT`：注释内容状态
- `COMMENT_END`：注释结束状态（遇到 `-->` 时进入）
- `CDATA_START`：CDATA 开始状态（遇到 `<![CDATA[` 时进入）
- `IN_CDATA`：CDATA 内容状态
- `CDATA_END`：CDATA 结束状态（遇到 `]]>` 时进入）

### 标签验证
标签验证采用栈数据结构来追踪标签的嵌套关系：

1. 当遇到开始标签时，将其压入栈中。
2. 当遇到结束标签时，检查栈顶元素是否与当前结束标签匹配：
   - 如果匹配，将栈顶元素弹出。
   - 如果不匹配，输出标签不匹配的错误。
3. 当遇到自闭合标签时，不压入栈中（仅 XML 模式）。
4. 当遇到 HTML 空元素时，不压入栈中（仅 HTML 模式）。
5. 解析完成后，检查栈是否为空：
   - 如果为空，验证通过。
   - 如果不为空，输出缺少结束标签的错误。

## 技术栈

- **编程语言**：C++11
- **构建工具**：CMake 3.10 或更高版本
- **依赖**：标准 C++ 库

## 许可证

TagSentry 采用 MIT 许可证，详情请参考 LICENSE 文件。