// 第 6 章 6.2 基于迭代器的复制 —— 练习
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all copy_iterators_exercise.cpp -o copy_iterators_exercise.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow copy_iterators_exercise.cpp -o copy_iterators_exercise.exe -lstdc++exp
// 运行时检查：补完 TODO，编译运行，所有行都显示“通过”就说明做对了。
// 先看示例 copy_iterators.cpp 的 [1]（copy 的循环）、[2]（目标怎么腾地方）、[3]（copy_n 的个数）、[6]（move）。
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <print>
#include <string>
#include <string_view>
#include <vector>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

void printc(const auto& c, std::string_view name = {})
{
    if (!name.empty())
    {
        std::print("{}: ", name);
    }
    for (const auto& element : c)
    {
        std::print("[{}] ", element);
    }
    std::println("");
}

// ============================================================
// 练习 1：预测结果（先自己想，把答案填进 ans_ 变量，再运行看对不对）
//   源数据三题共用：pool = {"red", "green", "blue"}，长度 3、5、4，一共 3 个元素。
//
//   三件要用的工具，每个给一行调用和预期结果：
//     std::count(c.begin(), c.end(), "");     数 c 里有几个空串
//                                             对 {"a", "", ""} 返回 2
//     auto stop = std::copy(first, last, dest);   把元素写进 dest，返回“写完之后停在哪”
//                                             写 2 个进一个有 5 格的容器，stop 距 end() 还有 3 格
//     std::copy_if(first, last, dest, pred);  对源里每个元素问一次 pred，true 的才写进 dest
//                                             3 个元素里 2 个返回 true → pred 调 3 次、dest 前进 2 次
// ============================================================
int ans_p1 = 2; // TODO：P1 tall 先造了 size() + 2 = 5 格，再 copy 进 3 个词，还剩几格空串
int ans_p2 = 2; // TODO：P2 room 有 5 格，copy 写进 3 个，room.end() - stop 等于几
int ans_p3 = 3; // TODO：P3 用 copy_if 挑长度 > 3 的词，谓词被调用了几次（不是写出了几个）

void test1()
{
    const std::vector<std::string> pool{"red", "green", "blue"};

    {
        // P1
        std::vector<std::string> tall(pool.size() + 2);
        std::copy(pool.begin(), pool.end(), tall.begin());
        printc(tall, "  tall");
        check(ans_p1 == std::count(tall.begin(), tall.end(), ""), "练习 1：P1");
    }
    {
        // P2
        std::vector<std::string> room(5);
        const auto stop = std::copy(pool.begin(), pool.end(), room.begin());
        check(ans_p2 == room.end() - stop, "练习 1：P2");
    }
    {
        // P3
        int asked = 0;
        std::vector<std::string> picked;
        std::copy_if(pool.begin(),
                     pool.end(),
                     std::back_inserter(picked),
                     [&asked](const std::string& s)
                     {
                         ++asked;
                         return s.size() > 3;
                     });
        printc(picked, "  长度 > 3 的词");
        std::println("  谓词调用 {} 次，写出 {} 个", asked, picked.size());
        check(ans_p3 == asked, "练习 1：P3");
    }
}

// ============================================================
// 练习 2：自己写复制，把目标腾好地方
//   用到的两个工具（都是一行调用 + 结果）：
//     std::copy_if(first, last, dest, pred)
//         std::vector<int> out;
//         std::copy_if(v.begin(), v.end(), std::back_inserter(out), [](int x) { return x > 0; });
//         对 v = {3, -1, 4}，out 得到 {3, 4}
//     std::copy_n(first, count, dest)
//         对 {7, 8, 9} 调 copy_n(begin(), 2, std::back_inserter(out))，out 追加 {7, 8}
//         count 是有符号的 ptrdiff_t，size() 是无符号的 size_t，混用会被 -Wsign-conversion 拦下
//
//   ① keep_at_least(src, min_len)：返回 src 里长度 >= min_len 的词，保持原有顺序。
//      调用例：keep_at_least({"red", "green", "blue"}, 4) → {"green", "blue"}
//      要求：用一次 std::copy_if，目标给 back_inserter，不要手写循环。
//   ② copy_head(src, n, dest)：清空 dest，只搬 src 前 n 个进去，返回实际搬了几个。
//      调用例：std::vector<int> out; copy_head({10, 20, 30}, 2, out) → 返回 2，out 变成 {10, 20}
//      边界：n 超过长度时只搬 src.size() 个并返回 src.size()；src 为空时返回 0，dest 为空。
//      要求：用一个 std::min 把 n 收进 src.size() 以内，再用一次 std::copy_n 搬。
// ============================================================
std::vector<std::string> keep_at_least(const std::vector<std::string>& src, std::size_t min_len)
{
    std::vector<std::string> result{};
    std::copy_if(src.begin(),
                 src.end(),
                 back_inserter(result),
                 [min_len](const std::string& word) { return word.size() >= min_len; });
    return result;
}

std::size_t copy_head(const std::vector<int>& src, std::size_t n, std::vector<int>& dest)
{
    // 改动（说明）：对，四步都对，test2 里的四个边界也全过了。
    //   · 题面那句“count 是 ptrdiff_t、size() 是 size_t”在本函数里没有咬人：n 和 src.size() 都是 size_t，
    //     std::min 两边同类型；copy_n 的 count 是个模板参数 Size，传 size_t 也合法。
    //     真会出问题的是 n 写成有符号类型（int / ptrdiff_t）的时候：std::min(size_t, int) 两边类型不同，直接推导失败，
    //     就算绕过去，比较时也会触发 -Wsign-conversion。那时才需要 static_cast<std::ptrdiff_t>。
    //   · dest.reserve(count) 不是要求，但正合适：一次开好 count 格，back_inserter 后面就不用反复扩容。
    //   · back_inserter 前面不带 std:: 也能编译：实参是 std::vector，ADL 会去 std 里找（5.1 节 [7]）。自己写代码带上 std:: 更清楚。
    dest.clear();
    const auto count = std::min(src.size(), n);
    dest.reserve(count);
    std::copy_n(src.begin(), count, std::back_inserter(dest));
    return count;
}

void test2()
{
    const std::vector<std::string> words{"red", "green", "blue", ""};
    printc(keep_at_least(words, 4), "  2① 长度 >= 4");
    check(keep_at_least(words, 4) == std::vector<std::string>{"green", "blue"}, "练习 2 ①：阈值 4 → green blue");
    check(keep_at_least(words, 5) == std::vector<std::string>{"green"}, "练习 2 ①：阈值 5 → 只剩 green");
    check(keep_at_least(words, 0).size() == 4, "练习 2 ①：阈值 0 时四个全要（包括空串）");
    check(keep_at_least({}, 3).empty(), "练习 2 ①：空源返回空");

    std::vector<int> out{99, 98};
    const auto first = copy_head({10, 20, 30}, 2, out);
    printc(out, "  2② 取前 2 个");
    check(first == 2 && out == std::vector<int>{10, 20}, "练习 2 ②：取前 2 个，旧的 99 98 被清掉");

    out = {7};
    const auto over = copy_head({1, 2, 3}, 10, out);
    check(over == 3 && out == std::vector<int>{1, 2, 3}, "练习 2 ②：n 超过长度时全搬");

    out = {5};
    const auto none = copy_head({}, 3, out);
    check(none == 0 && out.empty(), "练习 2 ②：空源返回 0，目标被清空");

    out = {5};
    const auto zero = copy_head({1, 2}, 0, out);
    check(zero == 0 && out.empty(), "练习 2 ②：n 为 0 时一个也不搬");
}

// ============================================================
// 练习 3：找 bug（两处，每处只改一个地方，别的不要动）
//   ① keep_short(src, limit)：保留长度 <= limit 的词。
//      现在 keep_short({"red", "green", "blue"}, 3) 一个都不留，red 的长度正好等于 3 却被排除了；
//      换成 limit = 4 时只留下 red，长度正好 4 的 blue 同样被排除。
//      期望：门槛是“到 limit 为止都算”，limit 3 → red；limit 4 → red blue；limit 5 才轮到 green。
//   ② drain(src, dest)：把 src 的词搬进 dest，搬完之后 src 每一格都变成空串，返回搬走的个数。
//      现在 dest 拿到了词，但 src 里的词还在原处，一点没变。
//      期望：dest 拿到全部词（先清空旧的），src.size() 不变，但每格内容被搬空。
// ============================================================
std::vector<std::string> keep_short(const std::vector<std::string>& src, std::size_t limit)
{
    std::vector<std::string> out;
    std::copy_if(src.begin(), src.end(), std::back_inserter(out), [limit](const std::string& s) { return s.size() <= limit; });
    return out;
}

std::size_t drain(std::vector<std::string>& src, std::vector<std::string>& dest)
{
    dest.clear();
    std::move(src.begin(), src.end(), std::back_inserter(dest));
    return dest.size();
}

void test3()
{
    const std::vector<std::string> words{"red", "green", "blue"};
    printc(keep_short(words, 3), "  3① limit 3");
    printc(keep_short(words, 4), "  3① limit 4");
    check(keep_short(words, 3) == std::vector<std::string>{"red"}, "练习 3 ①：limit 3 只留 red");
    check(keep_short(words, 4) == std::vector<std::string>{"red", "blue"}, "练习 3 ①：limit 4 时长度正好 4 的 blue 留下");

    std::vector<std::string> src{"alpha", "beta"};
    std::vector<std::string> dest{"旧内容"};
    const auto moved = drain(src, dest);
    printc(src, "  3② 搬完的 src");
    printc(dest, "  3② 搬完的 dest");
    check(moved == 2 && dest == std::vector<std::string>{"alpha", "beta"}, "练习 3 ②：dest 拿到全部词，旧的被清掉");
    check(src.size() == 2 && std::count(src.begin(), src.end(), "") == 2, "练习 3 ②：src 长度不变，每格被搬空");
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
// 1. 示例 [2] 里这一行类型全对，能编译，运行也不报错：
//        std::vector<std::string> v2{};
//        std::copy(v1.begin(), v1.end(), v2.begin());
//    (a) 它运行时的问题是什么？
// 你的答案：v2不会自己扩容，写进去是未定义行为。
//    (b) 为什么编译器和 copy 本身都发现不了？（提示：copy 收到了什么，它看不见什么）
// 你的答案：copy只拿到迭代器，不知道容器大小。
// 改动（补充）：对。再补一句“它到底看得见什么、看不见什么”，这就是模板 + 迭代器的代价：
//   看得见：一个输出迭代器 dest，类型上只要满足“能 *dest = x、能 ++dest”就够；
//   看不见：这个迭代器属于哪个容器、容器有多大、dest 后面那一格是不是真的能放东西。
//   所以编译器查不出问题（类型全对），copy 也查不出（没有可以问的地方）。
//   运行时编译器插入的检查（Debug 迭代器 / _GLIBCXX_ASSERTIONS）有时能抓到，但那是库的额外实现，标准不要求。
//
// 2. 循环体是 *dest++ = *first++，两个 ++ 都是后缀。
//    (a) 为什么第一个元素被写进 dest 出发时指的那一格，而不是下一格？“赋值在前进之前”这句话在拆解这一步里怎么体现？
// 你的答案：因为是后缀++，会先赋值旧值，再同时前进。
// 改动（补充）：对。把“旧值”这个词落实一下就是 [1] 里那张表的一行：
//   *first++   交出 first 现在指的那个元素（读值），然后 first 前进一格
//   *dest++    交出 dest 现在指的那个位置（这是“旧位置”），然后 dest 前进一格
//   关键在 dest 这边：赋值得到的目标是“前进之前”的那一格，所以第 1 轮一定落在 dest[0]。
//   要是先 ++ 再取位置，第一格就被跳过去了 —— 下一问就是这个。
//    (b) 如果把这两个后缀 ++ 改成 ++*dest = *first 之类的写法（让 dest 先前进再赋值），5 个词复制完的结果会变成什么样？
// 你的答案：++*dest = *first一直前进不了，会进入死循环。
// 改动（纠正）：这一问有三层，分开看。
//   · 符号先看错位了：++*dest 里的 ++ 加在 *dest 上，意思是“把 dest 指向的那个元素加一”，dest 自己一步没动。
//     元素是 std::string，它没有 operator++，所以这一行编译不过：
//       clang：error: cannot increment value of type 'std::string'
//     “让 dest 先前进再赋值”要写成 *++dest = *first。
//   · 死循环也不成立：循环条件只看 first，右边是 *first++，first 每轮照样前进，5 轮后 first == last，循环会停。
//     就算写成 *++dest = *first，first 那头还是 *first++，同样每轮前进。
//   · 真按 *++dest = *first 跑：先 ++ 再赋值，第一个词写进 dest[1] 而不是 dest[0]；
//     第五个词写进 dest[5]，而 size 5 的 vector 只有 dest[0..4]，dest[5] 就是末尾之外 —— 越界写，未定义行为。
//     dest[0] 从头到尾没人写过，还是原来那个空串。
//
// 3. 示例 [6] 里出现了三个和 move 有关的东西。
//    (a) std::move(first, last, dest) 和 std::move(x) 分别做了什么？后者会不会搬运数据？
// 你的答案：前者一直重复做后者。后者返回x的右值引用。
// 改动（补充）：两半都对，各补一句就完整了。
//   · std::move(first, last, dest) 的循环体是 *dest++ = std::move(*first++)：每轮调用一次单参数的 std::move，
//     把 *first 变成一个右值，再交给 std::string 的移动赋值。所以“一直重复做后者”说得对。
//   · 题面还问了“后者会不会搬运数据”，这半句要明说：不会。std::move(x) 等价于
//     static_cast<std::remove_reference_t<decltype(x)>&&>(x)，只是换个类型（左值 → 右值引用），一个字节都没动。
//     搬运是紧接着的那次移动构造 / 移动赋值干的，本节里就是上面循环体里的 =。
//    (b) 只写 std::move(v1); 就把这一行当成“搬走了”，v1 会变成什么样？为什么？
// 你的答案：标准规定是有效且未指定的。
// 改动（纠正）：这句是“被移动过的对象”的规矩，但这一行根本没发生移动，所以不能这么答。
//   std::move(v1); 只是算出 v1 的右值引用，然后丢掉这个临时值。既没有移动构造，也没有移动赋值，
//   所以 v1 一点没变：元素还在、内容还在。示例 [6] 末尾的 (void)std::move(v) 之后又打印了一次 v，就是给这个看的。
//   “有效但未指定的状态”要等到真的有一次移动构造 / 移动赋值从 v1 取走内容之后才成立。
// ============================================================
