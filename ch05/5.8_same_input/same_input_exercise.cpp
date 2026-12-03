// 5.8 用相同的输入调用多个 lambda —— 练习
// 作答位置：练习 1 填三个整数；练习 2 写两个函数；练习 3 只改标出的两行；末尾在“你的答案”后面作答。
// test_ 开头的三个函数是写好的检查，直接运行即可。
// clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all same_input_exercise.cpp -o exercise.exe
// g++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow same_input_exercise.cpp -o exercise.exe -lstdc++exp
#include <array>
#include <cstddef>
#include <format>
#include <initializer_list>
#include <print>
#include <string>
#include <string_view>
#include <vector>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

// ==== 练习 1　填三个整数，预测 test_predictions 的结果 ====
// make_adder(k) 创建一个记住 k 的函数，以后调用它时才计算 x + k。
auto make_adder(int k)
{
    return [k](int x)
    {
        return x + k;
    };
}

// P1 填 ans_p1。用 k = 3 创建 add，之后把外面的 k 改成 20。add(5) 返回几？
int ans_p1 = 8;
// P2 填 ans_p2。两个函数分别加 1 和 10，都接收 4。把两次返回值相加，结果是几？
int ans_p2 = 19;
// P3 填 ans_p3。把上述两个函数放进数组，让每个输入 4、7、9 都经过两个函数。总共调用几次？
int ans_p3 = 6;

void test_predictions()
{
    int k = 3;
    auto add = make_adder(k);
    k = 20;
    check(ans_p1 == add(5), "P1 创建后改变外部变量");
    const std::array rules{make_adder(1), make_adder(10)};
    check(ans_p2 == rules[0](4) + rules[1](4), "P2 同一个输入的两个结果");
    int calls = 0;
    for (int x : {4, 7, 9})
    {
        for (const auto& rule : rules)
        {
            (void)rule(x);
            ++calls;
        }
    }
    check(ans_p3 == calls, "P3 所有输入的调用总数");
}

// ==== 练习 2　自己写：先造一种样式，再让一排样式处理同一个数 ====
//
// 这一段先说清楚"样式"是什么，两道题都要用它。
//
// 一个"样式"就是：给它一个整数，它返回包好括号的字符串。
//     样式 A 收到 12 → 返回 "[12]"
//     样式 B 收到 12 → 返回 "(12)>"
// 用法和普通函数一样：
//     auto s = make_wrapper('[', ']');   // s 就是"样式 A"
//     std::string out = s(12);           // 调用它 → out == "[12]"
//     out = s(0);                        // 同一个样式再用一次 → out == "[0]"
// 括号在造的时候定死，数字在调用的时候才给 —— 这就是示例 same_input.cpp [1] 干的事，
// 只不过示例里是直接打印，这里改成返回字符串，好让检查代码比较结果。
//
// ① 实现 make_wrapper(left, right)：造一个样式。
//    参数是两个字符，返回值是一个"收到 int、返回 std::string"的对象。
//        auto square = make_wrapper('[', ']');
//        square(-12)  →  "[-12]"     （负号要原样保留）
//        square(0)    →  "[0]"
//    要求：
//      · 两个字符按值存进返回的对象里 —— 造完以后改外面的变量，已经造好的样式不能跟着变
//      · 返回 std::string，不要直接打印
//    提示：std::format("{}{}{}", left, value, right) 能把三样拼起来。
//
// ② 实现 render_row(styles, value)：让一排样式处理同一个数字，按顺序收集结果。
//    styles 是一个数组，每个元素是一个样式（① 造出来的那种对象）。
//    例：styles 里依次放着方括号样式、圆括号样式
//        render_row(styles, 12)  →  {"[12]", "(12)"}
//    要点：
//      · 依次把同一个 value 交给每个样式，各调用一次
//      · 结果按"样式在数组里的顺序"排列 —— 方括号那个在前，它的结果就排在前面
//      · 空数组返回空 vector
//      · 遍历时用 const auto&，不要复制样式对象（检查会数复制次数）
//    检查代码用的是它自带的样式（编号 2、编号 1），所以这题不用等 ① 做完就能写。
auto make_wrapper(char left, char right)
{
    return [left, right](int x) -> std::string
    {
        return std::format("{}{}{}", left, x, right);
    };
}

template <typename Style, std::size_t N>
std::vector<std::string> render_row(const std::array<Style, N>& styles, int value)
{
    std::vector<std::string> result{};
    result.reserve(styles.size());

    for (const auto& style : styles)
    {
        result.push_back(style(value));
    }

    return result;
}

// 测试用的样式把编号和输入写在一起，例如编号 1 收到 12 会返回 "1/12"。它还记录复制次数和调用顺序。
struct ObservedStyle
{
    int id;
    std::vector<int>& visits;
    static inline int copies = 0;
    ObservedStyle(int number, std::vector<int>& log) : id(number), visits(log)
    {}
    ObservedStyle(const ObservedStyle& other) : id(other.id), visits(other.visits)
    {
        ++copies;
    }
    std::string operator()(int x) const
    {
        visits.push_back(id);
        return std::format("{}/{}", id, x);
    }
};

void test_implementation()
{
    char open = '[';
    auto square = make_wrapper(open, ']');
    open = '(';
    auto other = make_wrapper(open, '>');
    check(square(-12) == "[-12]", "2① 负数与创建时的括号");
    check(other(0) == "(0>" && square(0) == "[0]", "2① 两个样式可独立复用");
    std::vector<int> visits;
    const std::array styles{ObservedStyle{2, visits}, ObservedStyle{1, visits}};
    ObservedStyle::copies = 0;
    const auto result = render_row(styles, 12);
    check(result == std::vector<std::string>{"2/12", "1/12"}, "2② 同一个 12，按数组顺序收集结果");
    check(visits == std::vector<int>{2, 1}, "2② 各调用一次，顺序为 2、1");
    check(ObservedStyle::copies == 0, "2② 遍历时没有复制样式对象");
    check(render_row(std::array<ObservedStyle, 0>{}, 12).empty(), "2② 空数组返回空结果");
}

// ==== 练习 3　找 bug：只改这两处，每处一行 ====
// ① two_labels：用两个样式包同一个数字，中间加一个空格。
//      two_labels(-12) 应该是 "(-12) [-12]"，现在是 "(-12) [-11]"。
//    两个样式本身是对的，错在传进去的数字。
// ② collect_totals：两条"累计器"，初值 0 和 10。先各加 2，再各加 3。
//      应该得到 {2, 12, 5, 15}：第一个累计器 0+2=2、2+3=5；第二个 10+2=12、12+3=15。
//      现在得到 {2, 12, 3, 13} —— 每一轮都从初值重新算起。
//    累计器的状态存在它自己里面，所以问题出在循环变量：它拿到的是一份副本，改的是副本。
std::string two_labels(int value)
{
    auto round = [](int x)
    {
        return std::format("({})", x);
    };
    auto square = [](int x)
    {
        return std::format("[{}]", x);
    };
    return round(value) + " " + square(value); // 修改点 ①
}

// ② collect_totals 这条，见上面练习 3 的说明。
auto make_total(int initial)
{
    return [sum = initial](int x) mutable
    {
        return sum += x;
    };
}

auto collect_totals()
{
    std::array rules{make_total(0), make_total(10)};
    std::vector<int> results;
    for (int x : {2, 3})
    {
        for (auto& rule : rules) // 修改点 ②
        {
            results.push_back(rule(x));
        }
    }
    return results;
}

void test_fixes()
{
    check(two_labels(-12) == "(-12) [-12]", "3① 两个样式都接收 -12");
    check(collect_totals() == std::vector<int>{2, 12, 5, 15}, "3② 两条规则各自保留上轮累计值");
}

int main()
{
    test_predictions();
    test_implementation();
    test_fixes();
}

// ==== 思考题　每题在“你的答案”后写一两句 ====
// (a) 解释为什么 make_wrapper('(', ')') 和 make_wrapper('[', ']') 能放进同一个 std::array。
//     指出两者的类型由哪里决定，以及两对字符分别存在哪里。
// 你的答案：没理解
// 改动（补充）：两次调用都执行 make_wrapper 里的同一处 [left, right](int x)，得到同一种闭包类型的两个对象。
// 每个对象各自保存两个 char：一个存圆括号，另一个存方括号。数组要求元素类型一致，允许值不同；传入 12 分别得到 (12)、[12]。
// (b) 解释 for (const auto& f : {a, b}) 在哪里复制函数对象。a、b 是两个已有对象。
//     假设这个循环对三行输入各执行一次，总共复制几次？如果改用循环外已经建好的数组，只统计遍历，又是几次？
// 你的答案：传入lambda的时候。
// 改动：在进入循环体前，{a, b} 就用两个已有闭包各复制出一个列表元素。f 随后按引用绑定元素，f(x) 只把整数传进去。
// 每行重建列表，三行共 3 × 2 = 6 次。循环外已有数组时，只数引用遍历是 0 次。两种写法用计数类型实测分别为 6、0。
// (c) 解释练习 3② 修改前，第一轮给初值 10 的规则传入 2 后，数组里的那个对象保存几？
//     用“被修改的是哪个对象”说明第二轮为什么得到 13。
// 你的答案：是复制的副本。
// 改动（补充）：你找对了被修改的对象。旧版第一轮的局部 rule 从 10 加到 12，数组元素仍存 10。
// 第二轮从数组再复制一个值为 10 的 rule，加 3 得 13；你改成 auto& 后，两轮在同一元素上从 10 到 12 再到 15。
