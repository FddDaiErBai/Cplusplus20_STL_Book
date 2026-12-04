// 第 6 章 6.2 基于迭代器的复制：copy、copy_n、copy_if、move 和 back_inserter
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all copy_iterators.cpp -o copy_iterators.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow copy_iterators.cpp -o copy_iterators.exe -lstdc++exp
//
// 文件结构：[1] 到 [6] 从上到下排列，每个编号只出现一次。
//   每一节里依次是：说明、这一节用到的类和函数、一个 sectionN() 函数（运行这一节）。main 依次调用 section1() 到 section6()。
//
// ============================================================
// 复制类算法：把一段元素从一处搬到另一处。它们都不认识容器，只认识迭代器：
//
//   一对输入迭代器 [first, last) 圈出“从哪取到哪”。左开右闭，last 指向的位置本身不在范围内
//   一个输出迭代器 dest 指出“第一个写到哪”
//
//   算法                          作用                        返回
//   ---------------------------   -------------------------   ------------------------------
//   copy(first, last, dest)       全部复制                    dest 复制完之后停的位置
//   copy_n(first, n, dest)        复制前 n 个                 dest 复制完之后停的位置
//   copy_if(first, last, dest, p) 谓词 p 返回 true 的才复制    dest 复制完之后停的位置
//   move(first, last, dest)       逐个移动而不是复制          dest 移动完之后停的位置
//
//   ranges 版把第一个参数从“一对迭代器”换成“一个范围”，目标仍然是迭代器：
//   ranges::copy(源, dest)、ranges::copy_if(源, dest, 谓词)、ranges::move(源, dest)
//
//   回到“怎么给目标腾地方”这件事，有三条路：
//     ① 目标事先有足够多的元素（vector v2(v1.size())），给 v2.begin()
//     ② 目标从空开始，给 back_inserter(v2)，每写一个就 push_back 一个
//     ③ 目标是一个流（ostream_iterator），每写一个就 << 到流上
//
//   [1] copy 的循环体：*dest++ = *first++
//   [2] copy 不分配空间：目标要先有元素，或者换成 back_inserter
//   [3] copy_n：第二个参数是个数，不是结束位置
//   [4] copy_if：谓词调几次、写几个；ranges 版参数顺序不同
//   [5] ostream_iterator：算法直接往屏幕上写
//   [6] std::move 算法和 std::move(x) 是两回事
//
// 书上的错误：
//   · copy_if 的 lambda 写成 [](string& s)：源是 const 容器时元素是 const 的，string& 绑不上，
//     应该是 const std::string&。OCR 还把括号打乱了，成了 [(string& s)
//   · vector<string> v1、std::copy(...)、ranges::copy(...) 三处都缺分号
//   · 书末输出标签写成 after move1: 并出现两次，v1 和 v2 用同一个前缀，分不清谁是谁
//   · 移动之后 v1 显示成 [] [] [] [] []，文字说“v1 中的元素将为空”。实际 size() 还是 5，
//     是五个空字符串，元素并没有被删掉（[6] 打印 size 验证）
//   · “std::copy() 算法接受两个用于复制源范围的迭代器和一个用于复制目标范围的迭代器”：
//     目标只有一个迭代器，不是一个“范围”
// ============================================================
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <print>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// 打印一个容器的全部元素。不是本节的重点，只是让人少写几个循环。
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
// [1] copy 的循环体：*dest++ = *first++
//   std::copy 差不多就是这个函数，标准里没有规定实现，但这个等价形式两个库都认：
//
//       while (first != last) { *dest++ = *first++; }
//
//   两个 ++ 都是后缀，所以这一行拆成四步：取值 → 取位置 → 写进去 → 两边一起前进。
//   赋值在前进之前发生，写进去的就是 dest 出发时指的那一格。
//
//   拿 5 个词的 v1 走一遍。hand 先 resize(5)，五格都是空串：
//
//     轮次   first 指向   dest 指向   写完这一轮 hand
//     1      alpha        hand[0]     [alpha] [] [] [] []
//     2      beta         hand[1]     [alpha] [beta] [] [] []
//     3      gamma        hand[2]     [alpha] [beta] [gamma] [] []
//     4      delta        hand[3]     [alpha] [beta] [gamma] [delta] []
//     5      epsilon      hand[4]     [alpha] [beta] [gamma] [delta] [epsilon]
//     结束   first == last，此时 dest 停在 hand[5]，也就是 hand.end()
//
//   copy 把“停在哪”交回来，所以复制完想知道“写到哪个位置了”直接取返回值。
// ============================================================
template<typename InputIt, typename OutputIt>
OutputIt bw_copy(InputIt first, InputIt last, OutputIt dest)
{
    while (first != last)
    {
        *dest++ = *first++;
    }
    return dest;
}

void section1()
{
    std::println("[1] copy 的循环体");

    const std::vector<std::string> v1{"alpha", "beta", "gamma", "delta", "epsilon"};
    std::vector<std::string> hand(v1.size());
    const auto stop = bw_copy(v1.begin(), v1.end(), hand.begin());
    printc(hand, "  手写版");
    std::println("  返回的位置 == hand.end()？{}", stop == hand.end());

    std::vector<std::string> made(v1.size());
    const auto made_stop = std::copy(v1.begin(), v1.end(), made.begin());
    std::println("  std::copy 返回的位置 == made.end()？{}，两份结果一样？{}", made_stop == made.end(), hand == made);
}

// ============================================================
// [2] copy 不分配空间：目标要先有元素，或者换成 back_inserter
//   copy 只拿到一个输出迭代器，它看不见容器本身，没法 push_back、没法扩容，
//   甚至不知道后面还有没有地方。它能做的只有“往这一格写，然后前进”。
//
//   所以目标要先准备好元素：
//      std::vector<std::string> v2{};                       // size() == 0，一格都没有
//      std::copy(v1.begin(), v1.end(), v2.begin());         // v2.begin() 处没有元素，写进去是未定义行为
//   这一行类型全对，编译通过，运行时也不报错 —— 这正是它危险的地方（思考题 1 问这个）。
//
//   两种正确写法：
//     ① vector<string> v2(v1.size());   先造出 5 格，这时 v2.begin() 后面确实有地方
//     ② back_inserter(v2)               返回一个 back_insert_iterator，它的两个操作被规定成：
//                                          *it = x   等价于  v2.push_back(x)
//                                          ++it      什么也不做（容器自己变长了，没有“下一个位置”）
//
//   ranges::copy 只是省掉了源那一侧的 begin()/end()，目标这一侧的规则一个字都没变。
// ============================================================
void section2()
{
    std::println("\n[2] copy 不分配空间");

    const std::vector<std::string> v1{"alpha", "beta", "gamma", "delta", "epsilon"};

    std::vector<std::string> v2(v1.size());
    std::copy(v1.begin(), v1.end(), v2.begin());
    printc(v2, "  预先 size(5)");
    std::println("  v2.size() = {}", v2.size());

    std::vector<std::string> v3;
    std::copy(v1.begin(), v1.end(), std::back_inserter(v3));
    printc(v3, "  空容器 + back_inserter");
    std::println("  v3.size() = {}（从 0 长到 5）", v3.size());

    std::vector<std::string> v4;
    std::ranges::copy(v1, std::back_inserter(v4));
    printc(v4, "  ranges::copy");

    // 目标已有的元素不会被挤掉，back_inserter 是往后面接。
    std::vector<std::string> v5{"old1", "old2"};
    std::ranges::copy(v1, std::back_inserter(v5));
    std::println("  原有 2 个再追加 5 个 → size = {}，开头仍是 {} 和 {}", v5.size(), v5[0], v5[1]);
}

// ============================================================
// [3] copy_n：第二个参数是个数，不是结束位置
//   copy_n(first, n, dest) 依次复制 n 个元素，n 的类型是有符号的 ptrdiff_t
//   （也就是 difference_type），而 vector::size() 返回无符号的 size_t。
//   两者直接混用会触发 -Wsign-conversion，所以要显式转换。
//
//   走一遍：copy_n(v1.begin(), 3, ...) 依次写入 alpha、beta、gamma，写满 3 个就停，
//   delta 和 epsilon 从头到尾没被碰过。
//
//   copy_n 自己不做边界检查：n 是“调用者保证源里真的有这么多”。
//   源里只有 5 个而要 10 个，它会越过末尾继续读 5 个不存在的东西，属于未定义行为。
//   n 来自外部输入时，先和 size() 取较小值。
// ============================================================
void section3()
{
    std::println("\n[3] copy_n");

    const std::vector<std::string> v1{"alpha", "beta", "gamma", "delta", "epsilon"};

    std::vector<std::string> three;
    std::copy_n(v1.begin(), 3, std::back_inserter(three));
    printc(three, "  前 3 个");

    // 不安全，只写在注释里：想要 10 个，源里只有 5 个，会读越界（未定义行为）。
    // std::vector<std::string> bad;
    // std::copy_n(v1.begin(), 10, std::back_inserter(bad));

    const std::size_t want = 10;
    const std::size_t count = std::min(want, v1.size());
    std::vector<std::string> safe;
    std::copy_n(v1.begin(), static_cast<std::ptrdiff_t>(count), std::back_inserter(safe));
    std::println("  想要 10 个，源里 {} 个 → 实际复制 {} 个", v1.size(), safe.size());

    // 0 个也合法：一次也不写，返回值就是 dest 原样。
    std::vector<std::string> none;
    const auto no_stop = std::copy_n(v1.begin(), 0, std::back_inserter(none));
    std::println("  复制 0 个之后 size = {}（返回值是 back_insert_iterator，不好比较，只看结果）", none.size());
    (void)no_stop;
}

// ============================================================
// [4] copy_if：谓词调几次、写几个
//   签名 copy_if(first, last, dest, pred)：对源里每个元素都调用一次 pred，
//   返回 true 的才写进 dest。所以“谓词调用次数”和“写入次数”是两个数：
//   谓词恰好被调用 size() 次，dest 只前进命中的那么多次。
//
//   谓词参数要能接住元素的引用。源是 const 容器，元素是 const 的，所以写 const std::string&。
//
//   拿 5 个词走一遍，条件 s.size() > 4：
//
//     元素      长度   谓词结果   写入
//     alpha     5      true       ✔
//     beta      4      false      ✘
//     gamma     5      true       ✔
//     delta     5      true       ✔
//     epsilon   7      true       ✔
//
//   结果 4 个，beta 被挡掉。谓词被调用 5 次。
//
//   ranges 版把源收成一个范围、把谓词挪到最后：
//      ranges::copy_if(源, dest, 谓词)
//   参数个数没变，顺序变了，照着位置读一遍再写。
// ============================================================
void section4()
{
    std::println("\n[4] copy_if");

    const std::vector<std::string> v1{"alpha", "beta", "gamma", "delta", "epsilon"};
    int calls = 0;
    auto longer_than_four = [&calls](const std::string& s)
    {
        ++calls;
        return s.size() > 4;
    };

    std::vector<std::string> v4;
    std::copy_if(v1.begin(), v1.end(), std::back_inserter(v4), longer_than_four);
    printc(v4, "  长度 > 4");
    std::println("  谓词被调用 {} 次，写出了 {} 个", calls, v4.size());

    calls = 0;
    std::vector<std::string> v5;
    std::ranges::copy_if(v1, std::back_inserter(v5), longer_than_four);
    printc(v5, "  ranges 版");
    std::println("  谓词同样调用 {} 次，结果一样？{}", calls, v4 == v5);

    for (const auto& word : v1)
    {
        std::println("    {:<8} 长度 {}  {}", word, word.size(), word.size() > 4 ? "写入" : "跳过");
    }
}

// ============================================================
// [5] ostream_iterator：算法直接往屏幕上写
//   ostream_iterator<T> out_it(流, 分隔符) 是输出迭代器，两个操作被规定成：
//       *it = x   等价于   流 << x << 分隔符
//       ++it      什么也不做
//   于是任何以输出迭代器为目标的算法都能往屏幕上、往文件里、往字符串里写。
//
//   走一遍：ranges::copy(v1, out_it) 依次 << 五个词，每个后面再跟一个分隔符。
//   分隔符是在每个元素之后写的，最后一个也不例外，所以输出末尾一定多一个：
//       alpha beta gamma delta epsilon␠
//   想要“逗号分隔、最后不多一个”，ostream_iterator 做不到，得自己写循环。
//
//   换个流（ostringstream）就能把结果收进字符串，算法这一侧一个字都不用改。
// ============================================================
void section5()
{
    std::println("\n[5] ostream_iterator");

    const std::vector<std::string> v1{"alpha", "beta", "gamma", "delta", "epsilon"};

    std::print("  写到屏幕：");
    std::ostream_iterator<std::string> out_it(std::cout, " ");
    std::ranges::copy(v1, out_it);
    std::cout << "<- 多出来的那个空格\n";

    // 同一个目标迭代器也能配 copy_if：只挑长度正好为 4 的词。
    std::print("  只挑长度 4 的：");
    std::ostream_iterator<std::string> comma_it(std::cout, ", ");
    std::copy_if(v1.begin(), v1.end(), comma_it, [](const std::string& s) { return s.size() == 4; });
    std::cout << "<- 同样多一个 \", \"\n";

    // 换成 ostringstream，结果就落到一个 string 里，可以直接比较。
    std::ostringstream buf;
    std::ostream_iterator<std::string> buf_it(buf, "-");
    std::copy_n(v1.begin(), 3, buf_it);
    std::println("  收进字符串：\"{}\"（长度 {}）", buf.str(), buf.str().size());
}

// ============================================================
// [6] std::move 算法和 std::move(x) 是两回事
//   <algorithm> 里的 std::move 有三个参数，签名和 copy 一一对应：
//       move(first, last, dest)   循环体是 *dest++ = std::move(*first++)
//   std::string 的移动赋值直接把内部的字符缓冲区接过去，源那一格留下一个空的、
//   合法但内容未指定的字符串。
//
//   两个同名设备：
//     std::move(x)              一个参数，来自 <utility>，是类型转换，返回 x 的右值引用。
//                               它本身不动任何数据，搬运发生在接下来调用的移动构造/移动赋值里
//     std::move(first,last,dest) 三个参数，来自 <algorithm>，是算法，逐个元素做上面那件事
//
//   走一遍：v2 先 resize(5)，move(v1.begin(), v1.end(), v2.begin()) 之后
//   v2 拿到五个词；v1 仍然有 5 个元素（vector 的长度不会因为搬内容而变），只是每格被搬空。
//   所以打印 v1 看到的 [] [] [] [] [] 是五个空字符串，不是“没有元素”。
//
//   ranges 版 ranges::move(源, dest) 返回一个结构体 {in, out}，装着两个位置。
// ============================================================
void section6()
{
    std::println("\n[6] move");

    std::vector<std::string> v1{"alpha", "beta", "gamma", "delta", "epsilon"};
    std::vector<std::string> v2(v1.size());
    std::move(v1.begin(), v1.end(), v2.begin());
    printc(v2, "  搬到的 v2");
    printc(v1, "  搬完的 v1");
    std::println("  v1.size() 还是 {}，只是每格内容被搬空了", v1.size());

    std::vector<std::string> a{"one", "two", "three"};
    std::vector<std::string> b(a.size());
    const auto result = std::ranges::move(a, b.begin());
    printc(b, "  ranges::move 之后 b");
    std::println("  返回的 in 到了源末尾？{}，out 到了目标末尾？{}", result.in == a.end(), result.out == b.end());

    // 单参数的 std::move 只做类型转换；真正搬运的是 t 的移动构造函数。
    std::string s = "hello";
    const std::string t = std::move(s);
    std::println("  std::move(x) 之后 t = \"{}\"，s 的长度 {}（内容未指定，一般是空串）", t, s.size());

    // 什么都不写的“搬家”：只交出一个右值引用，v 一点没变。
    std::vector<std::string> v{"keep", "me"};
    (void)std::move(v);
    printc(v, "  只写 std::move(v) 之后");
}

int main()
{
    section1();
    section2();
    section3();
    section4();
    section5();
    section6();
}
