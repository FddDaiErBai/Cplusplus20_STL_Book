// 第 5 章 5.8 用相同的输入调用多个 lambda
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all same_input.cpp -o
// same_input.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow same_input.cpp -o same_input.exe
//       -lstdc++exp
//
// 文件结构：[1] 到 [3] 从上到下排列，每个编号只出现一次。
//   每一节里依次是：说明、这一节用到的类和函数、一个 sectionN() 函数（运行这一节）。main 依次调用 section1() 到 section3()。
//
// ============================================================
// 问题：同一个数字，想用四种括号各包一次 —— (1) [1] {1} |1|。
//   笨办法是写四行打印：
//       std::print("({})", 1);
//       std::print("[{}]", 1);
//       ...
//   想再加一种样式，就得再写一行；换个数字，四行全要改。
//
//   换个思路：写一个函数，"用哪对括号"是它的参数，它返回一个专门包这种括号的打印器。
//   于是两件事被拆开了：
//       · 样式（哪对括号）—— 创建打印器的时候定下来
//       · 数字          —— 调用打印器的时候才给
//   这就是这一节的主题：一个工厂，造出同一类型的多个对象，每个对象记着不同的样式。
//
//   [1] 造打印器：创建时给样式，调用时给数字
//   [2] 四个打印器排成一排，处理同一批数字
//   [3] 开销：写 for (auto f : {a, b}) 这样的循环，复制发生在哪两处
//
// 动手之前先看三个容易踩的坑（都是这段代码被抄错之后的样子，本文件不采用）：
//   · 形参写成 const char v，却往里传一个 int：1 会变成"编码为 1 的控制字符"，不是 '1'。
//     实测 format("{}{}{}", '(', v, ')') 得到三个字节，中间那个字节的值是 1，屏幕上看不见。
//   · 格式串写成 "{{}{}}"：这里的 {{ 和 }} 是"字面的花括号"，于是花括号不配对，
//     std::format 在编译期就报错：
//         error: The format string contains an invalid escape sequence
//     写成 "{{}}" 能编过，但输出是字面的 {}，三个参数一个都没用上。
//     正确写法是 "{}{}{}"，一个占位符对一个参数。
//   · 把 std::print 直接写进 lambda 体里：调用者拿不到字符串，返回类型是 void。
//     [1] 为了简单保留这种写法；练习里改成返回 std::string，好让检查代码比较结果。
// ============================================================
#include <array>
#include <initializer_list>
#include <print>
#include <type_traits>

// ============================================================
// [1] 造打印器：先定样式，再给数字
//   想打印 (12) 和 [12]。每次都需要三个值：左括号、数字、右括号。
//   同一个打印器会反复用同一对括号，所以创建时只给括号，数字留到调用时再给。
//
//   注意这里只写了"一处" lambda 表达式。round 和 square 都是它造出来的对象，
//   区别只在捕获到的数据不同（一个存 '(' 和 ')'，一个存 '[' 和 ']'）。
//   同一个 lambda 表达式 → 同一个闭包类 → 两个对象类型相同，这一点 [2] 要用到。
// ============================================================
auto make_printer(char left, char right)
{
    return [left, right](int value)
    {
        std::print("{}{}{}", left, value, right); // 三个 {} 依次取左括号、整数、右括号。
    };
}

void section1()
{
    std::println("[1] 造打印器");

    // 创建：这时只决定样式，还没有数字可打
    auto round = make_printer('(', ')');
    auto square = make_printer('[', ']');

    // 调用：这时才给数字。同一个打印器可以反复用，括号一直是那一对
    std::print("  ");
    round(12);
    std::print(" ");
    square(12);
    std::println("");

    // 两个对象来自同一处 lambda 表达式，所以类型相同。换捕获值只改变对象里的数据，不改变类型
    static_assert(std::is_same_v<decltype(round), decltype(square)>);
    std::println("  两个打印器类型相同吗？{}；一个打印器占 {} 字节（两个 char）", std::is_same_v<decltype(round), decltype(square)>,
                 sizeof(round));
}

// ============================================================
// [2] 四个打印器排成一排，处理同一批数字
//   要打印五行，每行四种样式。外层管数字，内层管样式。
//
//   拿第 2 行走一遍：
//       外层取出 value = 2
//       内层依次走过四个打印器，每个都执行 printer(2)
//           (2)   [2]   {2}   |2|
//       四次调用完成，外层才取 3
//   所以内层每一轮都把"本行的那一个数字"交给所有样式。
//   注意这和 5.6 的 concat 不一样：那里是上一步的结果喂给下一步，这里每个样式都直接读原来的 value。
//
//   四个打印器能放进同一个 std::array，是因为它们的类型相同（[1] 的 static_assert 验证过）。
//   数组的元素类型由第一个元素推导出来，后面三个必须能转成它 —— 类型不同就编不过。
// ============================================================
void section2()
{
    std::println("\n[2] 四个打印器处理同一批数字");

    const std::array printers{make_printer('(', ')'), make_printer('[', ']'), make_printer('{', '}'), make_printer('|', '|')};

    int calls = 0;
    for (int value : {1, 2, 3, 4, 5}) // {1, 2, 3, 4, 5} 会先变成一个列表，这个列表的细节在 [3] 讲
    {
        bool first = true;
        for (const auto& printer : printers)
        {
            if (!first)
            {
                std::print(" "); // 样式之间补一个空格，不然会连成 (1)[1]{1}|1|
            }
            printer(value);
            ++calls;
            first = false;
        }
        std::println("");
    }
    std::println("  5 行 × {} 种样式，实际调用 {} 次", printers.size(), calls);
}

// ============================================================
// [3] 开销：每行都写 for (auto f : {a, b}) 要复制谁
//   还是"两个对象处理同一个数"。为了看见复制，让每个 lambda 捕获一个带计数器的 Tag，
//   复制闭包就会复制里面的 Tag。每次调用只做整数加法，输入 3 经两个对象分别得到 13 和 23。
//
//   麻烦在于 {a, b} 这个东西。它不是数组，是一个初始化列表（initializer_list）：
//       · 循环开始时，先用 a、b 各复制一次，造出列表里的两个元素 ← 第一次复制
//       · 列表的元素是 const 的，所以 auto f 不能引用它们，只能再复制一份 ← 第二次复制
//   两个对象、两次复制 → 每个元素总共 2 次，一轮循环 4 次。
//
//   换个写法就能省掉一项：
//       for (const auto& f : {a, b})   f 直接引用列表元素，只保留"造列表"那一次 → 一轮 2 次
//   再换：把 a、b 先放进一个数组，循环只走数组
//       const std::array rules{a, b};      建表时复制 2 次（一次性）
//       for (const auto& f : rules)        遍历期间 0 次
//   数组的元素不是 const（只有数组本身是 const 时才是），所以 const auto& 直接绑定，不复制。
//
//   这三个数下面都会当场打印出来。
// ============================================================
struct Tag
{
    static inline int copies = 0;
    int offset;

    explicit Tag(int n) : offset(n)
    {}

    Tag(const Tag& other) : offset(other.offset) // 只有复制才走到这里；移动和构造不算
    {
        ++copies;
    }
};

auto make_tagged(int offset)
{
    return [tag = Tag{offset}](int value)
    {
        return tag.offset + value;
    };
}

void section3()
{
    std::println("\n[3] 开销：列表遍历复制几次");

    const auto a = make_tagged(10);
    const auto b = make_tagged(20);

    // 写法一：auto f —— 造列表 2 次 + 逐个复制给 f 2 次
    Tag::copies = 0;
    int total = 0;
    for (auto f : {a, b})
    {
        total += f(3);
    }
    std::println("  for (auto f : {{a, b}})        和 {}，复制 {} 次", total, Tag::copies);

    // 写法二：const auto& f —— 只保留造列表那 2 次
    Tag::copies = 0;
    total = 0;
    for (const auto& f : {a, b})
    {
        total += f(3);
    }
    std::println("  for (const auto& f : {{a, b}})  和 {}，复制 {} 次", total, Tag::copies);

    // 写法三：先建数组，再遍历数组 —— 复制只发生一次，之后每次遍历都是 0 次
    Tag::copies = 0;
    const std::array rules{a, b};
    const int setup_copies = Tag::copies; // 建表时的复制，单独记下来
    Tag::copies = 0;
    total = 0;
    for (const auto& f : rules)
    {
        total += f(3);
    }
    std::println("  数组 rules + const auto&        建表复制 {} 次，遍历复制 {} 次，和 {}", setup_copies, Tag::copies, total);

    std::println("  结论：{{a, b}} 每轮都要重建列表；循环外面建一次数组，遍历就不再复制");
}

int main()
{
    section1();
    section2();
    section3();
}
