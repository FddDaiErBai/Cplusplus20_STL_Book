// 5.7 将谓词与逻辑连接词结合起来 —— 练习
// 作答位置：练习 1 填四个整数；练习 2 实现两个函数；练习 3 只改标出的两行；末尾三题写在“你的答案”后面。
// test_predictions、test_implementation 和 test_fixes 是写好的检查，直接运行即可。
// clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all combine_predicates_exercise.cpp -o exercise.exe
// g++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow combine_predicates_exercise.cpp -o exercise.exe -lstdc++exp
#include <algorithm>
#include <array>
#include <functional>
#include <iterator>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

// ==== 练习 1　预测结果：在下面四个变量里各填一个整数 ====
// 每题都从头处理 0、1、2、3、4。left(x) 判断 x 是偶数，right(x) 判断 x >= 2。
// “调用一次”指程序进入一次 right 的函数体，返回 false 也计一次。
// P1　逐个计算 std::logical_and<>{}(left(x), right(x))。五个数处理完，right 被调用几次？
int ans_p1 = 5;
// P2　逐个计算 left(x) && right(x)。五个数处理完，right 被调用几次？
int ans_p2 = 3;
// P3　逐个计算 left(x) || right(x)。五个数处理完，right 被调用几次？
int ans_p3 = 2;
// P4　还是 P3 的表达式。五个数中，有几个使整个表达式返回 true？
int ans_p4 = 4;

void test_predictions()
{
    constexpr std::array xs{0, 1, 2, 3, 4};
    int calls = 0;
    auto left = [](int x)
    {
        return x % 2 == 0;
    };
    auto right = [&calls](int x)
    {
        ++calls;
        return x >= 2;
    };
    for (int x : xs)
    {
        (void)std::logical_and<>{}(left(x), right(x));
    }
    check(calls == ans_p1, "P1 普通函数连接");
    calls = 0;
    for (int x : xs)
    {
        (void)(left(x) && right(x));
    }
    check(calls == ans_p2, "P2 短路与");
    calls = 0;
    const auto hits = std::count_if(xs.begin(), xs.end(), [&](int x) { return left(x) || right(x); });
    check(calls == ans_p3, "P3 短路或");
    check(hits == ans_p4, "P4 保留数量");
}

// ==== 练习 2　自己写：实现 combine 和 make_window ====
// ① 实现 combine 的函数体，返回一个接收单个样本的 lambda。调用方式如下：
//     auto pred = combine(op, left, right);   // 创建并保存规则，此时没有样本要判断
//     bool keep = pred(item);                // 现在才判断 item，把结果交给 keep
// 调用 pred(item) 时，让 left 和 right 各判断同一个 item 一次，再调用一次 op。
// op 的第一个参数是 left 的结果，第二个是 right 的结果；pred 返回 op 给出的答案。
// 例：left 判断偶数，right 判断负数，op 规定“第一个真且第二个假”时才保留。样本值 4 应保留，-2 应丢弃。
// 实现要求：lambda 自己保存三个函数对象，按 const 引用接收样本。测试会统计函数调用次数和样本复制次数。
template <typename Op, typename Left, typename Right>
auto combine(Op op, Left left, Right right)
{
    return [join = std::move(op), first = std::move(left), second = std::move(right)](const auto& word)
    {
        return join(first(word), second(word));
    };
}

// ② 实现 make_window(lo, hi)，返回一个判断整数是否属于 [lo, hi) 的 lambda。
// 调用示例：auto inside = make_window(-2, 3);
//           inside(-3) → false，inside(-2) → true，inside(2) → true，inside(3) → false。
// 实现要求：写两个小谓词，一个判断下界，一个判断上界，各自按值保存所需边界。
// 把它们交给上一题的 combine，用“两个条件都成立”组合起来，返回组合后的规则。
auto make_window(int lo, int hi)
{
    //auto low = [lo](auto x)
    //{
    //    return x >= lo;
    //};
    //auto high = [hi](auto x)
    //{
    //    return x < hi;
    //};
    // 改动（补充）：low、high 是左值，传给按值形参时各复制一次。用带计数的谓词复测，建规则共 2 复制、2 移动；
    // 在调用处直接传两个临时谓词是 0 复制、2 移动。这笔账只在创建规则时算，你的两个谓词各只保存一个 int。
    return combine(std::logical_and{}, [lo](auto x) { return x >= lo; }, [hi](auto x) { return x < hi; });
}

// 下面是检查代码。Sample 给普通整数加了一个复制计数器，复制一次 Sample，copies 就会加 1。
struct Sample
{
    int value = 4;
    static inline int copies = 0;
    Sample() = default;
    Sample(const Sample& other) : value(other.value)
    {
        ++copies;
    }
};

void test_implementation()
{
    int left_calls = 0;
    int right_calls = 0;
    auto even = [&left_calls](const Sample& s)
    {
        ++left_calls;
        return s.value % 2 == 0;
    };
    auto negative = [&right_calls](const Sample& s)
    {
        ++right_calls;
        return s.value < 0;
    };
    // 特意选了一个会区分左右的连接词。如果误把 negative 的答案放到第一个位置，输入 4 就能测出来。
    auto left_only = [](bool first, bool second)
    {
        return first && !second;
    };
    auto pred = combine(left_only, even, negative);
    Sample item;
    check(pred(item), "① (真, 假) 的参数位置正确");
    item.value = -2;
    check(!pred(item), "① (真, 真) 按指定连接词处理");
    item.value = -3;
    check(!pred(item), "① (假, 真) 按指定连接词处理");
    check(left_calls == 3 && right_calls == 3, "① 两个谓词各执行三次");
    check(Sample::copies == 0, "① 没有复制输入对象");

    // 先建规则，再交给算法。检查整个输出序列，就能同时发现漏掉下界、误收上界或中间少选的情况。
    const auto window = make_window(-2, 3);
    constexpr std::array xs{-3, -2, 0, 2, 3, 4};
    std::vector<int> kept;
    std::copy_if(xs.begin(), xs.end(), std::back_inserter(kept), window);
    check(kept == std::vector<int>{-2, 0, 2}, "② copy_if 保留正确的元素和顺序");
    check(make_window(8, 9)(8) && !make_window(8, 9)(9), "② 更换边界，保留下界、排除上界");
    check(!make_window(5, 5)(5), "② 上下界相同形成空区间");
}

// ==== 练习 3　找 bug：只改这两处，每处改一行 ====
// ① 修改 ends_in_b 里标记的 return。要求：只有非空字符串的最后一个字符为 'b' 时才返回 true。
// 目前 ends_in_b("") 返回 true。改完后应满足："" → false，"bb" → true，"ba" → false。
bool ends_in_b(std::string_view word)
{
    // 改动（补充）：空串先返回 false，修复正确。若末字符不是 b，rfind 可能继续向前找；word.ends_with('b') 只需判断末字符。
    return !word.empty() && word.rfind('b') == word.size() - 1; // 修改点 ①
}

// ② 修改 either 里标记的 return，实现短路或。每次先调用 lhs(x)；根据结果执行下面对应的一行：
//    lhs(x) 为真：直接返回 true，rhs 的调用次数应为 0。
//    lhs(x) 为假：调用 rhs(x) 一次，返回它的结果。
// 测试中 lhs 判断正数，rhs 判断零。现在 rule(1) 返回 true，但多调用了一次 rhs。
template <typename Left, typename Right>
auto either(Left left, Right right)
{
    return [lhs = std::move(left), rhs = std::move(right)](const auto& x)
    {
        return lhs(x) || rhs(x); // 修改点 ②
    };
}

void test_fixes()
{
    check(!ends_in_b(""), "找 bug ①：空串没有后缀 b");
    check(ends_in_b("bb") && !ends_in_b("ba"), "找 bug ①：末尾和中途的 b");
    int calls = 0;
    auto rule = either([](int x) { return x > 0; },
                       [&calls](int x)
                       {
                           ++calls;
                           return x == 0;
                       });
    constexpr bool positive = rule(1);
    check(positive && calls == 0, "找 bug ②：左真跳过右边");
    calls = 0;
    const bool zero = rule(0);
    const bool negative = rule(-1);
    check(zero && !negative && calls == 2, "找 bug ②：左假时采用右侧结果");
}

int main()
{
    test_predictions();
    test_implementation();
    test_fixes();
}

// ==== 思考题　每题在“你的答案”后写一句或两句 ====
// (a) 看练习 3② 修改前的那行 std::logical_or<>{}(lhs(x), rhs(x))。从 calls = 0 开始，单独执行 rule(1)。
//     写出此后 calls 的值，并解释 rhs 加一发生在进入 logical_or 函数体之前还是之后。若编译器内联，计数会变吗？
// 你的答案：calls=1,rhs加一发生在进入logical_or函数体之前。不会吧。
// 改动：原版 rule(1) 的两个实参都求值一次，但只有 rhs 的函数体写了 ++calls，所以 calls 从 0 变成 1。
// 加一发生在进入 logical_or 前，这点答对了。内联也要保留可观察结果；你的短路版在 lhs(1) 为真时跳过 rhs，计数为 0。
//
// (b) auto inside = make_window(-2, 3); 执行完后，原来的形参 lo 和 hi 已经销毁。
//     调用 inside(0) 为什么仍能读到 -2 和 3？指出 inside 保存了哪两个谓词，以及每个谓词保存了哪个整数。
// 你的答案：因为内部按值传参了lo和hi，分别被左右两个谓词保存。
// 改动（补充）：保存整数的动作叫按值捕获：[lo] 把 -2 存进第一个谓词，[hi] 把 3 存进第二个
// （上面被注释掉的 low、high 就是这两个谓词）。inside 里的 first 和 second 分别持有它们，
// 因此 make_window 返回、形参销毁之后，inside(0) 仍然读得到 -2 和 3。
//
// (c) 假设 pred 用 auto x 按值接收样本，里面的 even 和 negative 都用 const Sample& 接收样本。
//     对同一个已有对象 item 调用 pred(item) 一千次。写出总复制次数，并指出复制发生在哪一次参数传递上。
// 你的答案：没理解。
// 改动（补充）：只看一次 pred(item)：题设的 auto x 用已有 item 初始化一个新的 Sample，这一步复制 1 次。
// even(x) 和 negative(x) 的 const Sample& 都绑定同一个 x，各复制 0 次。重复 1000 次，共 1000 × (1 + 0 + 0) = 1000 次。
// 对照你的实际写法：最外层也是 const auto&，同一输入调用 1000 次实测 0 次复制。
