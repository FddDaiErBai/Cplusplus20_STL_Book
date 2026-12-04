// 第 6 章 6.3 将容器元素连接到一个字符串中 —— 练习
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all join_strings_exercise.cpp -o join_strings_exercise.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow join_strings_exercise.cpp -o join_strings_exercise.exe -lstdc++exp
// 运行时检查：补完 TODO，编译运行，所有行都显示“通过”就说明做对了。
// 先看示例 join_strings.cpp 的 [1]（尾巴分隔符）、[3]（分隔符放前面）、[4]（返回 ostream&）、[6]（收容器）。
#include <cstddef>
#include <iterator>
#include <list>
#include <print>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

// ============================================================
// 本节的主角，和示例里一模一样，直接拿来用。
//   ① 把 [it, end_it) 按 sep 写进 o，返回 o
//   ② 转交给 ①，返回 std::string
//   ③ 收容器，拆成 begin/end 交给 ②
// ============================================================
namespace bw {

template<typename I>
std::ostream& join(I it, I end_it, std::ostream& o, std::string_view sep = "")
{
    if (it != end_it)
    {
        o << *it++;
    }
    while (it != end_it)
    {
        o << sep << *it++;
    }
    return o;
}

template<typename I>
std::string join(I it, I end_it, std::string_view sep = "")
{
    std::ostringstream ostr;
    join(it, end_it, ostr, sep);
    return ostr.str();
}

std::string join(const auto& c, std::string_view sep = "")
{
    return join(std::begin(c), std::end(c), sep);
}

} // namespace bw

// ============================================================
// 练习 1：预测结果（先自己想，把答案填进 ans_ 变量，再运行看对不对）
//   源数据三题共用：pool = {"red", "green", "blue"}，长度分别是 3、5、4。
//
//   三件要用的工具，每个给一行调用和预期结果：
//     bw::join(容器, 分隔符)            把元素用分隔符连成一个 std::string
//                                       bw::join({"a", "bb"}, "-") → "a-bb"
//     std::string::size()               返回字符个数（std::size_t）
//                                       std::string("a-bb").size() → 4
//     std::ranges::distance(视图)       视图里一共有几个元素，返回 std::ptrdiff_t
//                                       distance(views::join({"ab","c"})) → 3
// ============================================================
std::size_t ans_p1 = 14;    // TODO：P1 join(pool, "-") 的长度。"-" 每个 1 个字符，一共几个
std::size_t ans_p2 = 16;    // TODO：P2 join(pool, "::") 的长度。"::" 每个 2 个字符，一共几个
std::ptrdiff_t ans_p3 = 12; // TODO：P3 views::join(pool) 里一共几个 char
bool ans_p4 = true;         // TODO：P4 空容器 join 出来的字符串，长度是不是 0

void test1()
{
    const std::vector<std::string> pool{"red", "green", "blue"};

    {
        // P1
        const std::string joined = bw::join(pool, "-");
        std::println("  P1 \"{}\"", joined);
        check(ans_p1 == joined.size(), "练习 1：P1");
    }
    {
        // P2
        const std::string joined = bw::join(pool, "::");
        std::println("  P2 \"{}\"", joined);
        check(ans_p2 == joined.size(), "练习 1：P2");
    }
    {
        // P3
        const auto flat = std::views::join(pool);
        std::println("  P3 压平后 {} 个字符", std::ranges::distance(flat));
        check(ans_p3 == std::ranges::distance(flat), "练习 1：P3");
    }
    {
        // P4
        const std::vector<std::string> none{};
        const std::string joined = bw::join(none, ", ");
        std::println("  P4 空容器的结果 \"{}\"", joined);
        check(ans_p4 == joined.empty(), "练习 1：P4");
    }
}

// ============================================================
// 练习 2：自己写 join
//   要用的三样东西（都是一行调用 + 结果）：
//     std::ostringstream ostr;
//         ostr << 42 << '-' << 7;
//         ostr.str();                     // "42-7"，任何有 operator<< 的类型都能塞
//     ostr.str() 每次调用都把缓冲区拷一份交出来，不会清空缓冲区
//
//     "第一个元素先写，剩下的每个元素前面先写分隔符"：
//         ostr << first;                  // 第一个，前面不加东西
//         for (剩下的) ostr << sep << x;  // 其余每个都先垫一个 sep
//
//     const auto& 形参（缩写函数模板，C++20）：
//         直接收容器 / 数组 / 视图，内部用 std::begin(c) / std::end(c) 拆开
//
//   ① join_with(parts, sep)：把 parts 用 sep 连成一个 std::string。
//      调用例：join_with({"a", "bb"}, "::") → "a::bb"
//      边界：空 vector → ""；只有一个元素 → 那一项本身，不带分隔符。
//      要求：自己造 ostringstream 写循环，不要转手调 bw::join（那是抄答案）。
//   ② join_numbers(nums, sep)：把 int 用 sep 连起来，返回 std::string。
//      调用例：join_numbers({1, 2, 3}, "-") → "1-2-3"
//      边界：空 vector → ""。
//      要点：ostringstream 的 << 认识 int，不用 to_string 也不用自己攒字符串。
//   ③ join_any(c, sep)：任意容器，用 sep 连起来。
//      调用例：std::list<std::string>{"ada", "bob"} → join_any(名字, "/") → "ada/bob"
//      要求：形参写成 const auto&，内部转交给 ① 或 bw::join 都行。
// ============================================================
// 改动（纠正）：原来用 &word != &parts.back() 判断“是不是最后一个”，测试确实全过，
//   但这是坏习惯，三个理由：
//     1. 它就是思考题 1(a) 说的“后置版本”——你在拿当前位置跟末尾比，信息是“事后”的。
//        而 [3] 的 if + while 只需要“我是不是第一个”，开头就有。
//     2. 不通用。std::vector<bool> 的 &word 根本取不到地址（元素是代理对象）；
//        元素按值返回的视图（transform_view 之类）拿到的是临时量的地址，永远不等于
//        &back()，于是分隔符一个都不写，还静默不报错。list/deque 能过只是碰巧。
//     3. 多一次 back() 调用，也多一遍指针语义，读者要多想一步才看懂。
//   改成 [3] 的照抄版：先写第一个，剩下的每个前面垫 sep。下标从 1 起就是 ++it 的容器版。
std::string join_with(const std::vector<std::string>& parts, std::string_view sep)
{
    std::ostringstream ostr{};
    if (!parts.empty())
    {
        ostr << parts.front();
    }
    for (std::size_t i = 1; i < parts.size(); ++i)
    {
        ostr << sep << parts[i];
    }
    return ostr.str();
}

// 改动（纠正）：同一个毛病，改法同上。另外循环变量原来叫 word，这里的元素是 int。
std::string join_numbers(const std::vector<int>& nums, std::string_view sep)
{
    std::ostringstream ostr{};
    if (!nums.empty())
    {
        ostr << nums.front();
    }
    for (std::size_t i = 1; i < nums.size(); ++i)
    {
        ostr << sep << nums[i];
    }
    return ostr.str();
}

std::string join_any(const auto& c, std::string_view sep)
{
    return bw::join(c, sep);
}

void test2()
{
    check(join_with({"a", "bb"}, "::") == "a::bb", "练习 2 ①：两个词，多字符分隔符");
    check(join_with({"solo"}, ", ") == "solo", "练习 2 ①：一个元素不带分隔符");
    check(join_with({}, ", ").empty(), "练习 2 ①：空 vector 得到空串");
    check(join_with({"a", "b", "c"}, "") == "abc", "练习 2 ①：空串当分隔符");

    check(join_numbers({1, 2, 3}, "-") == "1-2-3", "练习 2 ②：三个数字");
    check(join_numbers({}, "-").empty(), "练习 2 ②：空 vector 得到空串");
    check(join_numbers({-5}, ", ") == "-5", "练习 2 ②：负数、单个元素");

    const std::list<std::string> names{"ada", "bob"};
    check(join_any(names, "/") == "ada/bob", "练习 2 ③：list 也能连");
    const std::vector<int> nums{7, 8};
    check(join_any(nums, " + ") == "7 + 8", "练习 2 ③：元素不是字符串也行");
    check(join_any(std::vector<std::string>{}, ",").empty(), "练习 2 ③：空容器");
}

// ============================================================
// 练习 3：找 bug
//   下面两个函数各有一处 bug。测试会告诉你结果不对，位置不标。
//   ① 用 ", " 连 {"a", "b", "c"}，期望 "a, b, c"
//   ② 用 "-" 连 {"a", "b", "c"}，期望 "a-b-c"
//   提示：两处都在循环里，函数签名都是对的。
// ============================================================
namespace bug {

// 把 [it, end_it) 用 sep 连起来写进 o
template<typename I>
std::ostream& join_tail(I it, I end_it, std::ostream& o, std::string_view sep = "")
{
    if (it != end_it)
    {
        o << *it++;
    }
    while (it != end_it)
    {
        o << sep << *it++;
    }
    return o;
}

// 直接收容器，用下标走
std::string join_container(const std::vector<std::string>& c, std::string_view sep = "")
{
    std::ostringstream ostr;
    for (std::size_t i = 0; i < c.size(); ++i)
    {
        if (i > 0)
        {
            ostr << sep;
        }
        ostr << c[i];
    }
    return ostr.str();
}

} // namespace bug

void test3()
{
    const std::vector<std::string> words{"a", "b", "c"};

    {
        std::ostringstream buf;
        bug::join_tail(words.begin(), words.end(), buf, ", ");
        std::println("  3① 得到 \"{}\"，期望 \"a, b, c\"", buf.str());
        check(buf.str() == "a, b, c", "练习 3 ①：没有多余的分隔符");
    }
    {
        const std::string joined = bug::join_container(words, "-");
        std::println("  3② 得到 \"{}\"，期望 \"a-b-c\"", joined);
        check(joined == "a-b-c", "练习 3 ②：分隔符真的用上了");
    }
}

int main()
{
    test1();
    test2();
    test3();
}

// ============================================================
// 思考题（写在“你的答案：”后面，每一小题都要写）
//
// 1. [3] 里的循环分成 if 和 while 两段。
//    (a) 为什么“每个元素前面加分隔符、跳过第一个”比“每个元素后面加分隔符、跳过最后一个”简单？
// 你的答案：这样在处理完第一个元素之后可以接着<<后面的元素。
// 补充：方向对了，但没说到关键——两版的差别是“你手上有没有判断所需的信息”。前置版只
//   需要一个“我是不是第一个”的开关，循环开始前就知道（it == begin）；后置版要在写 sep
//   之前判断“这是不是最后一个”，而前向迭代器看不到下一个元素（对 input_iterator 连
//   next(it) 都做不到），所以只能先写、事后擦掉——那正好就是 [1] 的尾巴问题。
//   能提前决定的事别留到事后补救，这是这一节真正的一句话。
//    (b) 那个 if 看上去像是在防“空容器”。把它去掉、只留下 while，空容器会输出什么？那它到底在防什么？
// 你的答案：未定义行为。
// 纠正：不是未定义行为，也不会崩。空容器时 while 的条件一开始就是假，一次都不进循环，
//   输出空串——守“空”的从头到尾都是 while，不是 if。if 真正防的是“第一个元素前面多一个
//   分隔符”：只留 while 的话 {"a","b","c"} 会写成 ", a, b, c"。
//   注意这个错误比 UB 更难抓：不崩、不报错，只是多一个前缀，人眼很容易划过去。
//
// 2. [4] 里 ① 号重载的返回类型是 std::ostream&。
//    (a) 为什么必须是引用，不能写成 std::ostream？
// 你的答案：流对象不能拷贝。
// 补充：对，std::ostream 的拷贝构造是 deleted，按值返回这一行就编译不过。还有第二层：
//   返回引用意味着返回的是“你传进来的那个对象本身”，不是副本。所以链式那半截写的是
//   真实的 cout，而不是某个临时流——[4] 里 &back == &buf 成立就是这件事。
//    (b) bw::join(v.begin(), v.end(), cout, ", ") << '\n'; 里，后半截的 << 作用在哪个对象上？
// 你的答案：前面的流。
// 补充：再具体一点——就是传进去的 o 本身（同一块内存）。所以那半截等价于 std::cout << '\n';
//
// 3. 关于分隔符形参和三个重载。
//    (a) 分隔符为什么写成 std::string_view，而不是 const std::string&？调用 join(greek, ", ") 时两者各发生了什么？
// 你的答案：减少开销，能接受更多类型。
// 补充：题目问的是“各发生了什么”，要说到具体动作：
//     const std::string& 版 —— 每个调用点都先拿 ", " 造一个临时 std::string（构造 + 析构；
//       2 个字符走 SSO 不堆分配，但对象还是真的造了），再把引用绑上去。
//     string_view 版 —— 只存一个指针加一个长度，直接绑过去，一个对象都不造。
//   另外 string_view 能直接接 const char*、std::string、字面量、子串，不用先统一成一种类型。
//   代价是它不拥有数据：如果传进去的是临时 std::string，那句表达式一结束视图就悬空了。
//   这里 sep 只在函数体内用，所以安全。
//    (b) bw::join(greek, ", ") 和 bw::join(greek.begin(), greek.end(), ", ") 走的是同一个函数吗？如果不是，谁调用了谁？
// 你的答案：前者里面调用了后者。
// 补充：说对了，但实际是三级链条，不是两级：
//     join(greek, ", ")            命中 const auto& 那版
//       → join(begin, end, sep)    命中 (I, I, string_view) 那版，它造 ostringstream
//         → join(it, end_it, ostr, sep)   命中 (I, I, ostream&, string_view)，唯一的循环
//   真正的循环只有最里面那一份，外面两版都是把参数换个形状转交。
// ============================================================
