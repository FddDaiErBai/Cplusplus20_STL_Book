// 5.7 将谓词与逻辑连接词结合起来
// 给你一串英文单词，留下以 a 开头、同时以 b 结尾的词。整份示例都围绕这个筛选器展开。
// 先把两个小判断交给 copy_if，再数一数后缀判断执行几次，最后检查筛一个长单词要复制几次。
// 教材旁注：书中后缀公式在空串上会误判，第一段会演示原因。原文输出迭代器用了空分隔符，下面显式打印词间空格。
// clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all combine_predicates.cpp -o demo.exe
// g++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow combine_predicates.cpp -o demo.exe -lstdc++exp
#include <algorithm>
#include <array>
#include <functional>
#include <iterator>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// ==== [1] copy_if 每次给一个单词，怎样让它同时检查开头和结尾？ ====
// 先手算一次。拿到 "aabb"，问“开头是 a 吗”得到 true，问“结尾是 b 吗”也得到 true。
// 我们要求两个条件都成立，于是保留它。换成 "ax"，两个回答是 true、false，于是跳过它。
// 把“给我一个词，我回答要不要保留”写成函数，这个函数就是 copy_if 要的一元谓词。
//
// combine 分两次用，注意两次调用的括号里分别装着什么：
//   创建规则    wanted = combine(怎样合并答案, 怎样看开头, 怎样看结尾)    此时还没有单词
//   使用规则    wanted(word)                                            此时才做判断
// Op、Left、Right 是三个函数对象各自的类型，由编译器推导。捕获列表把对象移进返回的 lambda，
// 并给它们起名 join、first、second；combine 返回以后，wanted 仍然持有它们。
template <typename Op, typename Left, typename Right>
auto combine(Op op, Left left, Right right)
{
    return [join = std::move(op), first = std::move(left), second = std::move(right)](const auto& word)
    {
        // 两个判断都接收原来的 word。join 的第一个形参接收 first 的答案，第二个接收 second 的答案。
        return join(first(word), second(word));
    };
}

void section1()
{
    using namespace std::string_view_literals;
    const std::array words{"aabb"sv, "bbaa"sv, "foo"sv, "bar"sv, "abazb"sv, ""sv};
    auto begins = [](std::string_view word)
    {
        return word.starts_with('a');
    };
    auto ends = [](std::string_view word)
    {
        return word.ends_with('b');
    };

    // std::logical_and<>{} 创建一个能像函数那样调用的对象，给它两个 bool，只有两个都真时才返回真。
    const auto wanted = combine(std::logical_and<>{}, begins, ends);
    std::vector<std::string_view> kept;
    // 可以把这行读成：遍历 words，对每个词调用 wanted(word)，结果为真就把该词追加到 kept。
    std::copy_if(words.begin(), words.end(), std::back_inserter(kept), wanted);
    std::print("以 a 开头且以 b 结尾：");
    for (auto word : kept)
    {
        std::print(" {}", word);
    }
    std::println("");

    // 空串会被开头条件挡住，所以只看上面的筛选结果，发现不了书中的后缀错误。单独试一下后缀：
    // rfind 找不到 'b' 会返回 npos（无符号最大值）；空串长度为 0，size() - 1 也回绕成同一个值。
    const std::string_view empty;
    std::println("空串没有结尾：书中比较得到 {}，ends_with('b') 得到 {}", empty.rfind('b') == empty.size() - 1, ends(empty));
}

// ==== [2] 看见 "club" 的开头是 c，还要不要检查它的结尾？ ====
// 沿用刚才的规则。若要求“开头是 a 且结尾是 b”，只看首字母就知道 "club" 落选。
// 但 combine 的 join(first(word), second(word)) 是一次函数调用：进入 join 之前，两个实参都要算出来。
// 这句话只说明两边都执行；写在第一个实参位置也不保证先执行。即使 join 内部用了 &&，此时两个答案已经算完。
//
// 下面的 both 把 && 放在两次谓词调用之间。内置 && 先算左边，左边为假时跳过右边，这就叫短路。
// 如果要“开头是 a 或结尾是 b”，内置 || 在左边为真时短路。例如 "ax" 已经入选，可以跳过后缀检查。
template <typename Left, typename Right>
auto both(Left left, Right right)
{
    return [first = std::move(left), second = std::move(right)](const auto& word)
    {
        return first(word) && second(word);
    };
}

void section2()
{
    using namespace std::string_view_literals;
    const std::array words{"ax"sv, "aabb"sv, "club"sv, "foo"sv, "bar"sv, ""sv};
    int suffix_calls = 0;
    auto begins = [](std::string_view word)
    {
        return word.starts_with('a');
    };
    auto ends = [&suffix_calls](std::string_view word)
    {
        ++suffix_calls; // 走进函数体就加一，即使这个词最后落选也照数。
        return word.ends_with('b');
    };
    auto measure = [&](std::string_view label, const auto& rule)
    {
        suffix_calls = 0;
        const auto hits = std::count_if(words.begin(), words.end(), rule);
        std::println("{}：入选 {} 个，检查后缀 {} 次", label, hits, suffix_calls);
    };
    // 六个词中，两个以 a 开头。顺着三行输出看：普通函数每个词都查后缀；&& 只查这两个；|| 只查另外四个。
    measure("普通函数连接 AND", combine(std::logical_and<>{}, begins, ends));
    measure("内置 &&", both(begins, ends));
    measure("内置 ||", [&](std::string_view word) { return begins(word) || ends(word); });
}

// ==== [3] 只读一个长单词，复制发生在哪一行？ ====
// 前面用 string_view 借用已有字符。现在换成一个真正拥有字符串的 Word，好把复制这个动作数出来。
// 想象调用 rule(input)，input 是已经存在的 Word。若形参写 auto x，就要用 input 复制构造一个 x；
// 写 const auto& x，x 就直接引用 input。两种情况下，后面的 begins、ends 都可以借用 x。
struct Word
{
    static inline int copies = 0;
    std::string text;

    explicit Word(std::string value) : text(std::move(value))
    {}
    Word(const Word& other) : text(other.text)
    {
        ++copies; // 只有用一个已有 Word 复制出另一个 Word 才会走到这里。
    }
};

void section3()
{
    const Word input{std::string(127, 'a') + 'b'};
    auto begins = [](const Word& w)
    {
        return w.text.starts_with('a');
    };
    auto ends = [](const Word& w)
    {
        return w.text.ends_with('b');
    };
    auto by_value = [begins, ends](auto x)
    {
        return begins(x) && ends(x);
    };
    auto by_ref = both(begins, ends); // both 返回的 lambda 用 const auto& 接收输入。
    auto measure = [&](std::string_view label, const auto& rule)
    {
        Word::copies = 0;
        int hits = 0;
        for (int i = 0; i < 1000; ++i)
        {
            hits += static_cast<int>(rule(input)); // 直接问 1000 次，排除向结果容器写单词的开销。
        }
        std::println("{}：命中 {} 次，复制输入 {} 次，谓词对象 {} 字节", label, hits, Word::copies, sizeof(rule));
    };
    // 两行都应命中 1000 次。比较“复制输入”这一列，就能看出只改接收方式的代价。
    measure("auto x", by_value);
    measure("const auto& x", by_ref);
}

int main()
{
    section1();
    section2();
    section3();
}
