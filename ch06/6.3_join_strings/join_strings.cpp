// 第 6 章 6.3 将容器元素连接到一个字符串中：自己写一个带分隔符的 join
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all join_strings.cpp -o join_strings.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow join_strings.cpp -o join_strings.exe -lstdc++exp
//
// 文件结构：[1] 到 [6] 从上到下排列，每个编号只出现一次。
//   每一节里依次是：说明、这一节用到的类和函数、一个 sectionN() 函数（运行这一节）。main 依次调用 section1() 到 section6()。
//
// ============================================================
// 需求：把容器里的元素用分隔符连成一个字符串。
//   {"alpha", "beta", "gamma"} + ", "  →  "alpha, beta, gamma"
//   注意这里不是字符串拼接（那是 find/replace 那类做法），而是“一堆元素 + 一个夹在中间的分隔符”。
//
// 算法库没有这个函数，所以 6.2 节那套“迭代器 + 自己写循环”的思路直接派上用场：写一个函数，写三遍。
//
//   重载                                     调用                                结果
//   ---------------------------------------  ----------------------------------  ---------------------------
//   ostream& join(it, end_it, o, sep = "")   join(v.begin(), v.end(), cout, ",")  直接写到流上，返回那个流
//   string   join(it, end_it, sep = "")      join(v.begin(), v.end(), ",")         返回一个 std::string
//   string   join(const auto& c, sep = "")   join(v, ",")                          直接把容器交进去
//
//   三条重载是套娃：第三个调用第二个，第二个内部造一个 ostringstream 交给第一个。
//   真正的循环只有一份，在第一个里。
//
//   全部规则就一句话：分隔符写在“每个元素之前”，第一个元素除外。
//
//   [1] 问题的由来：for 循环在每个元素后面都跟一个分隔符，尾巴上多出一个
//   [2] views::join：把“字符串的序列”摊平成“字符的序列”，但不给分隔符
//   [3] 自己写 join：分隔符放在前面，跳过第一个
//   [4] 返回 ostream&：为什么是引用，调用方怎么接着往下写
//   [5] 要一个 string：把 ostringstream 当目标流传进去
//   [6] 再省一步：参数直接收容器；顺带看 list 和视图
//
// 书上的错误：
//   · "How to do it" 里第一段 bw::join 没有 return o;，函数声明返回 ostream&，走到函数末尾不返回是未定义行为。
//     "How it works" 里重贴了一遍，那个版本才带 return
//   · OCR 把 PDF 的排版行号混进了代码，正文里出现了 "7 return o; 8 } 9 }" 这样的碎片
//   · 书中 greek_view 那段写的输出是 alphabetagramadalteapsilon，重复的字符被 OCR 吃掉了；
//     正确结果是 alphabetagammadeltaepsilon（26 个字符）
//   · 书中说“这个示例中的大部分工作由迭代器和 ostream 对象完成”，但整个例子没有调用任何算法，
//     迭代器只是自己手写循环的游标
//   · 代码用了 views::join 和 std::numbers，书里没给出对应的头文件 <ranges> 和 <numbers>
//   · “其可以与 ranges::view 对象一起工作”这句，靠的是 join(greek_view, ":") 落在 const auto& 形参上。
//     这要求那个视图能通过 const 对象遍历，不是所有视图都满足（[6] 末尾说）
// ============================================================
#include <iosfwd>
#include <iostream>
#include <list>
#include <numbers>
#include <print>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

// ============================================================
// 本节的主角都放在 bw 命名空间里，避免和标准库将来可能出现的同名函数撞车。
// 下面三个重载的顺序就是套娃的顺序：最底下那个干活，上面两个转交。
// ============================================================
namespace bw {

// ① 干活的那个：把 [it, end_it) 按 sep 写进 o。
//    第一个元素单独处理（前面不加分隔符），剩下的每个元素前面都先写一次 sep。
//    返回 o 本身（引用），这样调用方可以接着 <<。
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

// ② 要一个字符串而不是写到屏幕：造一个 ostringstream 当目标流，转交给 ①。
//    ostringstream 是 ostream 的派生类，能绑到 ostream& 上，所以不用为它另写一遍循环。
//    ostr.str() 把缓冲区里的内容拷成一个 std::string 交出来。
template<typename I>
std::string join(I it, I end_it, std::string_view sep = "")
{
    std::ostringstream ostr;
    join(it, end_it, ostr, sep);
    return ostr.str();
}

// ③ 再省一步：直接给容器，不写 begin() / end()。
//    const auto& 是 C++20 的缩写函数模板，等价于 template<typename C> ... (const C& c, ...)。
//    std::begin / std::end 对容器、C 数组、视图都成立，所以这个重载的适用范围最广。
std::string join(const auto& c, std::string_view sep = "")
{
    return join(std::begin(c), std::end(c), sep);
}

} // namespace bw

// ============================================================
// [1] 问题的由来：for 循环在每个元素后面都跟一个分隔符，尾巴上多出一个
//   最直觉的写法是“每个元素后面跟一个分隔符”：
//
//       for (auto v : greek) cout << v << ", ";
//
//   5 个元素就写了 5 个分隔符。夹在中间的只需要 4 个，最后一个纯属多余：
//
//       alpha, beta, gamma, delta, epsilon,
//                                        ^ 这个逗号不该有
//
//   测试时随手扫一眼可能看不出来，但生成 CSV、拼 SQL、写配置文件时，
//   末尾这个多余的分隔符会被下游当成“后面还有一个空字段”。
// ============================================================
void section1()
{
    std::println("\n[1] for 循环拼出来的尾巴");

    const std::vector<std::string> greek{"alpha", "beta", "gamma", "delta", "epsilon"};

    std::print("  for 循环：");
    for (const auto& word : greek)
    {
        std::print("{}, ", word);
    }
    std::println("<- 末尾多出来的 \", \"");

    // 拼进一个字符串里，长度能直接数出来。
    std::string naive;
    for (const auto& word : greek)
    {
        naive += word;
        naive += ", ";
    }
    const auto tail = std::string_view(naive).substr(naive.size() - 2);
    std::println("  拼成字符串：{} 个字符，以 \"{}\" 结尾", naive.size(), tail);
    std::println("  5 个词 26 个字符，5 个 \", \" 10 个字符；想要的只有 4 个分隔符，多的那个是 2 个字符");
}

// ============================================================
// [2] views::join：把“字符串的序列”摊平成“字符的序列”，但不给分隔符
//   <ranges> 里的 views::join 做的是“把两层容器压成一层”：
//
//       vector<string>  →  string 是 char 的序列  →  压成一段连续的 char
//       vector<vector<int>>  →  内层是 int 的序列  →  压成一段连续的 int
//
//   它压平之后不插任何东西，所以 5 个词首尾直接接上：
//
//       alphabetagammadeltaepsilon
//
//   两件事要分清：
//     · 它是**视图**，不是 std::string。没有 size() 之外的那些字符串操作，也没法要求它“换个分隔符”
//     · 它是惰性的：每次遍历都到源容器里重新走一遍，本身不存数据。所以源容器必须在它活着的时候一直存在
//   想要分隔符，views::join 帮不上忙，得自己写。
// ============================================================
void section2()
{
    std::println("\n[2] views::join：摊平，但不给分隔符");

    const std::vector<std::string> greek{"alpha", "beta", "gamma", "delta", "epsilon"};
    auto greek_view = std::views::join(greek);

    std::print("  for (const char c : greek_view)：");
    for (const char c : greek_view)
    {
        std::print("{}", c);
    }
    std::println("");
    std::println("  一共 {} 个字符（5+4+5+5+7），没插分隔符", std::ranges::distance(greek_view));

    // 换一种元素类型也一样：压平的是一层，跟元素是不是 char 无关。
    const std::vector<std::vector<int>> rows{{1, 2}, {3}, {4, 5, 6}};
    std::print("  vector<vector<int>> 压平后：");
    for (const int x : std::views::join(rows))
    {
        std::print("{} ", x);
    }
    std::println("");
}

// ============================================================
// [3] 自己写 join：分隔符放在前面，跳过第一个
//   两条路都走得通，选“放前面”是因为它只需要回答一个问题：现在是不是第一个？
//
//     放后面：每个元素写完之后跟 sep，除非它是最后一个  → 每次都要先问“下一个还在吗”
//     放前面：第一个元素不写 sep，之后每个元素前面先写 sep → 只需要一个 if，把第一个单独拿出来
//
//   代码就两段：if 处理第一个，while 处理剩下的。
//
//   拿 greek 的 5 个词走一遍，sep 是 ", "：
//
//     轮次            这一轮写什么      累计输出
//     --------------  ---------------  --------------------------------
//     第 1 轮（if）    alpha            alpha
//     第 2 轮（while） ", " + beta      alpha, beta
//     第 3 轮（while） ", " + gamma     alpha, beta, gamma
//     第 4 轮（while） ", " + delta     alpha, beta, gamma, delta
//     第 5 轮（while） ", " + epsilon   alpha, beta, gamma, delta, epsilon
//     结束            it == end_it，sep 一共写了 4 个
//
//   每一轮 *it++ 都是“取当前元素，然后 it 前进一格”，和 6.2 节 copy 的循环体同一个动作。
// ============================================================
void section3()
{
    std::println("\n[3] 自己写 join：分隔符放前面，跳过第一个");

    const std::vector<std::string> greek{"alpha", "beta", "gamma", "delta", "epsilon"};

    std::print("  bw::join(greek.begin(), greek.end(), cout, \", \")：");
    bw::join(greek.begin(), greek.end(), std::cout, ", ");
    std::println("");

    std::print("  换个分隔符 \" | \"：");
    bw::join(greek.begin(), greek.end(), std::cout, " | ");
    std::println("");

    // 分隔符是 string_view，多字符、空串都行。
    std::print("  空串当分隔符：");
    bw::join(greek.begin(), greek.end(), std::cout, "");
    std::println("");
}

// ============================================================
// [4] 返回 ostream&：为什么是引用，调用方怎么接着往下写
//   返回类型写 std::ostream& 而不是 std::ostream，因为流对象**不能拷贝**
//   （std::ostream 的拷贝构造是 delete 的），按值返回根本编译不过。
//
//   返回引用还有个直接的好处：返回的就是传进去的那个流，于是一行能接着写
//
//       bw::join(greek.begin(), greek.end(), cout, ", ") << '\n';
//
//   后半截的 << 作用在 ① 返回的那个 cout 上，和把两条语句分开写完全一样。
//
//   边界两种，都靠同一个 if 兜住：
//     · 空范围：if 不成立，while 也不进，什么都没写，返回流
//     · 一个元素：if 写掉它，while 不进，不产生分隔符
// ============================================================
void section4()
{
    std::println("\n[4] 返回 ostream&：接着往下写");

    const std::vector<std::string> greek{"alpha", "beta", "gamma", "delta", "epsilon"};

    std::print("  ");
    bw::join(greek.begin(), greek.end(), std::cout, ", ") << "  <- 这半截是 << 出来的\n";

    // 空范围和单个元素：两种不产生（多余）分隔符的边界。
    const std::vector<std::string> none{};
    std::print("  空容器：\"");
    bw::join(none.begin(), none.end(), std::cout, ", ");
    std::println("\"");

    const std::vector<std::string> one{"solo"};
    std::print("  一个元素：\"");
    bw::join(one.begin(), one.end(), std::cout, ", ");
    std::println("\"");

    // 返回的引用指向哪个对象：就是传进去那个。
    std::ostringstream buf;
    const std::ostream& back = bw::join(greek.begin(), greek.end(), buf, ",");
    std::println("  返回的就是传进去的那个流？{}", &back == static_cast<const std::ostream*>(&buf));
}

// ============================================================
// [5] 要一个 string：把 ostringstream 当目标流传进去
//   很多场景要的不是“现在打印出来”，而是“先拿到一个字符串”，比如返回值、比较、写进结构体。
//
//   ② 号重载只做三件事：造一个 ostringstream、把它当 ostream 交给 ①、把结果转成 string。
//   关键点是 ostringstream 继承自 ostream，所以它能绑到 std::ostream& 形参上，
//   ①号那份循环一个字都不用改。
//
//   拿到的 std::string 和普通字符串没区别：能 ==、能 +、能取 size()。
// ============================================================
void section5()
{
    std::println("\n[5] 要一个 string：ostringstream 当目标流");

    const std::vector<std::string> greek{"alpha", "beta", "gamma", "delta", "epsilon"};
    const std::string joined = bw::join(greek.begin(), greek.end(), ", ");

    std::println("  \"{}\"", joined);
    std::println("  长度 {}，和字面量相等？{}", joined.size(), joined == "alpha, beta, gamma, delta, epsilon");

    std::print("  能接着拼：");
    std::println("\"{}\"", joined + "!");
}

// ============================================================
// [6] 再省一步：参数直接收容器；顺带看 list 和视图
//   ③ 号重载用 const auto& 收容器，内部把它拆成 begin / end 交给 ②。
//   用 std::begin / std::end 而不是 c.begin() / c.end()，这样 C 数组和视图也能走这条路。
//
//   三个实际用法：
//     · vector<string>，只写 join(greek, ", ")        —— 不用写 begin / end
//     · list<double> 装 <numbers> 里的常量             —— 只要求前向迭代器，链表照样能连
//     · views::join 出来的视图                         —— 元素是 char，用 ":" 连成一串
//
//   分隔符形参写成 std::string_view，不是 const std::string&：
//   字面量 ", " 能直接绑上去，不会先构造一个临时的 std::string，也不用为它分配内存。
//   string_view 只是“一段字符的地址 + 长度”，看一眼不拥有任何东西。
//
//   一个限制：③ 号形参是 const auto&，所以传进去的容器得能通过 const 对象遍历。
//   普通容器、数组、ref_view / join_view 都没问题；但 filter_view 这类必须在位可变的视图不行，
//   那时要自己写 begin() / end() 走 ② 号。
// ============================================================
void section6()
{
    std::println("\n[6] 再省一步：直接给容器");

    const std::vector<std::string> greek{"alpha", "beta", "gamma", "delta", "epsilon"};
    std::println("  join(greek, \", \")：\"{}\"", bw::join(greek, ", "));
    std::println("  join(greek)（默认分隔符是空串）：\"{}\"", bw::join(greek));

    // 只要求前向迭代器：链表顺序走得动，就能连。
    namespace num = std::numbers;
    const std::list<double> constants{num::pi, num::e, num::sqrt2};
    std::println("  list<double>：\"{}\"", bw::join(constants, ", "));

    // 视图也是范围，直接交进去。元素是 char，所以每个字符之间都夹一个 ":"。
    auto greek_view = std::views::join(greek);
    std::println("  视图：\"{}\"", bw::join(greek_view, ":"));

    // 一个元素都没有的容器：返回空串。
    std::println("  空容器：\"{}\"", bw::join(std::vector<std::string>{}, ", "));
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
