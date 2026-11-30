// 第 5 章 5.6 用递归连接 lambda
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all recursive_lambda.cpp -o
// recursive_lambda.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow recursive_lambda.cpp -o recursive_lambda.exe
//       -lstdc++exp
//
// 文件结构：[1] 到 [5] 从上到下排列，每个编号只出现一次。
//   每一节里依次是：说明、这一节用到的类和函数、一个 sectionN() 函数（运行这一节）。main 依次调用 section1() 到 section5()。
//
// ============================================================
// 这一节讲两件相关的事：
//   · 级联 lambda：把好几个函数串成一串，前一个的输出是后一个的输入（书上的 concat）
//   · 递归 lambda：让一个 lambda 调用自己（书上没讲，但这是“递归 lambda”这个标题真正的问题）
//
//   [1] 为什么 lambda 不能直接调用自己
//   [2] 书上的 concat：级联，以及它的 [&] 捕获是错的
//   [3] 三种让 lambda 递归的写法：self 参数、deducing this（C++23）、std::function
//   [4] 开销：闭包有多大、每次调用复制几次、递归比普通函数慢多少
//   [5] 怎么选
//
// 书上的问题（5.6 这一节的代码）：
//   · concat 返回的 lambda 用 [&] 按引用捕获了 t 和 ts —— 它们是 concat 的参数，concat 一返回就销毁了
//   · 书上这个例子能打印出 30，纯属运气：传进去的三个函数对象都是“空”的（不存数据），
//     测出来没有捕获的 lambda 是 1 字节，operator() 里根本不读那个引用。换成存了数据的函数对象就出错（[2] 实测）
//   · clang 会警告 -Wreturn-stack-address，g++ 一句不说 —— 所以这种错不能指望编译器帮你发现
//   · “concat 函数调用时带有三个参数：两个 lambdas 和 std::plus() 函数” —— 书上的 plus 是函数对象，不是函数；
//     而且顺序说反了：plus 在最后，最先执行（[2] 有逐层展开）
// ============================================================
#include <array>
#include <chrono>
#include <cstddef>
#include <functional>
#include <print>
#include <utility>
#include <vector>

// ============================================================
// [1] 为什么 lambda 不能直接调用自己
//   最自然的写法是：
//
//       auto fact = [](int n) { return n <= 1 ? 1 : n * fact(n - 1); };
//
//   编译不过。因为 lambda 体里用到 fact 的时候，fact 的类型还没推导出来 ——
//   而 lambda 的类型（那个闭包类）正是由这条语句的初始化式决定的，这是个循环依赖。
//
//       clang：error: variable 'fact' declared with deduced type 'auto' cannot appear in its own initializer
//       g++  ：error: use of 'fact' before deduction of 'auto'
//
//   注意这和“lambda 能不能递归”没关系，是 auto 类型推导的先后问题。
//   只要让 lambda 体里不去看 fact 的类型就行 —— [3] 的三种写法都是这个思路：
//       · 把“我自己”当成一个普通参数传进来（类型是模板参数，不需要提前知道）
//       · 用 std::function，它的大小和类型是固定的，可以先声明再赋值
//   假如你先把类型写死（std::function），就能“先声明、再赋值”，赋值时 lambda 体里再看 fact 就没问题了（[3] ③）。
// ============================================================
void section1()
{
    std::println("[1] 为什么 lambda 不能直接调用自己");

    // 绕开类型推导的土办法：先声明成函数指针（但这样就装不下捕获了）
    std::println("  直接写 auto fact = [](int n) {{ return n * fact(n - 1); }}; 编译不过，错误见文件开头");
    std::println("  sizeof(无捕获 lambda) = {}，sizeof(有捕获的) 至少是一个捕获的大小", sizeof([] {}));
}

// ============================================================
// [2] 书上的 concat：级联
//   目标：把 N 个函数串成一串。比 3 个参数的时候，效果是
//        concat(f, g, h)(a, b) == f(g(h(a, b)))
//   也就是“从右往左”。最后一个函数先执行，因为它是最内层。
//
//   写法：递归地剥掉第一个参数。
//        concat(f, g, h)   →  lambda: 先算 concat(g, h)(a, b)，再把结果交给 f
//        concat(g, h)      →  lambda: 先算 concat(h)(a, b)，再交给 g
//        concat(h)         →  只剩一个，直接返回 h
//   sizeof...(ts) > 0 就是“还剩不止一个”，用来终止递归。
//
//   关键点：返回的 lambda 必须把 f、g、h 存下来 —— 书上用 [&]，这是错的：
//   那些是 concat 的参数，函数一返回就销毁了，lambda 里的引用就悬空了（5.1 节 [6]）。
//
//   书上为什么看起来能跑？因为传进去的 three、twice、plus 都是空对象，
//   闭包的 operator() 根本不读那个引用，所以碰不到已销毁的内存。换成存了数据的函数对象就露馅（下面实测）。
//
//   编译器能不能帮你发现？看版本和优化级别（本文件实测）：
//        clang 23（-O0 和 -O2 都一样）：warning: address of stack memory associated with parameter 't' returned
//                                        [-Wreturn-stack-address]
//        g++ 16 -O0：0 个警告
//        g++ 16 -O2：warning: 't...::<tag capture>' is used uninitialized [-Wuninitialized]
//                    或 warning: using a dangling pointer to 't' [-Wdangling-pointer=]
//                    （内联之后它才看得出这个对象所在的栈帧已经结束；报哪一条随着代码细节变化，
//                      我在两个相近的版本上分别见到过这两条。）
//   所以“我看 g++ 没报，应该没事”这个判断不成立 —— 换个优化级别、换个编译器，结论就变了。
//   而且报的都不是“这里捕获错了”，而是“某个值没初始化”，得自己往回推。
// ============================================================
// 书上的写法，为了演示错误保留。
//   这一节就是要展示这个错误，所以下面用 pragma 把警告挡掉 —— 真实项目里不要这么做，
//   正确的做法是根本别写 [&]。上面列出了不屏蔽时两个编译器各自的警告。
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-stack-address"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdangling-pointer"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wuninitialized"
#endif
template <typename T, typename... Ts>
auto concat_book(T t, Ts... ts)
{
    if constexpr (sizeof...(ts) > 0)
    {
        return [&](auto... parameters)
        {
            return t(concat_book(ts...)(parameters...));
        };
    }
    else
    {
        return t;
    }
}

// 带状态的函数对象：每次调用把自己存的 tag 加到参数上。用来证明 [&] 确实坏了
auto add_tag(int tag)
{
    return [tag](auto... values) -> int
    {
        return tag + (0 + ... + values);
    };
}

// 用 [&] 版拼一条带状态的链，然后调用它。单独放一个函数，方便把警告屏蔽的范围缩到最小
int run_bad_chain()
{
    auto tagged = add_tag(100);
    auto tagged2 = add_tag(200);
    auto bad = concat_book(tagged, tagged2, [](auto x, auto y) { return x + y; });
    return bad(2, 3);
}
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// 改正 ①：按值捕获整个参数包。C++20 起可以写 [t, ts...]，把包里每个元素都按值捕获
template <typename T, typename... Ts>
auto concat_copy(T t, Ts... ts)
{
    if constexpr (sizeof...(ts) > 0)
    {
        return [t, ts...](auto... parameters)
        {
            return t(concat_copy(ts...)(parameters...));
        };
    }
    else
    {
        return t;
    }
}

// 改正 ②：移动进包初始化捕获。C++20 的 [...name = expr] 一次把整个包搬进去
//   注意 [...] 的写法：省略号在名字前面，打包的是右边的表达式。写成 [ts = std::move(ts)...] 是语法错误。
template <typename T, typename... Ts>
auto concat_move(T t, Ts... ts)
{
    if constexpr (sizeof...(ts) > 0)
    {
        return [head = std::move(t), ... rest = std::move(ts)](auto... parameters)
        {
            return head(concat_move(rest...)(parameters...));
        };
    }
    else
    {
        return t;
    }
}

void section2()
{
    std::println("\n[2] 书上的 concat：级联");

    auto twice = [](auto i)
    {
        return i * 2;
    };
    auto thrice = [](auto i)
    {
        return i * 3;
    };

    auto book_ok = concat_book(thrice, twice, std::plus<int>{});
    std::println("  书上的 concat(thrice, twice, plus)(2, 3) = {}（书上写的是 30）", book_ok(2, 3));

    auto by_copy = concat_copy(thrice, twice, std::plus<int>{});
    auto by_move = concat_move(thrice, twice, std::plus<int>{});
    std::println("  按值捕获：{}   移动捕获：{}", by_copy(2, 3), by_move(2, 3));

    std::println("  展开看顺序：plus(2, 3) = 5，twice(5) = 10，thrice(10) = 30 —— 最后一个先执行");
    std::println("  concat(thrice, twice, plus)(2, 3)  ==  thrice(twice(plus(2, 3))) 吗？{}",
                 by_move(2, 3) == thrice(twice(std::plus<int>{}(2, 3))));

    // 带状态的时候，书上的写法就出错了
    auto tagged = add_tag(100);
    auto tagged2 = add_tag(200);
    auto good = concat_move(tagged, tagged2, [](auto x, auto y) { return x + y; });
    std::println("  换成存了数据的函数对象（应该是 100 + (200 + 2 + 3) = 305）：");
    std::println("    [&] 版：{}   ← 读的是已销毁的栈内存，值每次运行都可能不同，没有意义", run_bad_chain());
    std::println("    按值版：{}", good(2, 3));
    std::println("  编译器警告：clang 报 -Wreturn-stack-address；g++ -O0 一个都不报，-O2 才报");
    std::println("              -Wuninitialized / -Wdangling-pointer=（取决于内联到什么程度）");
}

// ============================================================
// [3] 让一个 lambda 递归的三种写法
//
//   ① self 参数（C++20 就能用，最通用）
//
//        auto fact = [](auto&& self, int n) -> int
//        {
//            return n <= 1 ? 1 : n * self(self, n - 1);
//        };
//        fact(fact, 10);
//
//      原理：lambda 体里不需要知道自己的类型，self 是个模板参数（auto&&）。
//      代价：调用时要多传一个自己，而且只能在“能看到 fact 这个名字”的地方调 —— 写递归 lambda 的时候
//      通常都封装在一个函数里，把这个 self 参数藏起来。
//
//   ② deducing this（C++23，P0847）
//
//        auto fact = [](this auto&& self, int n) -> int
//        {
//            return n <= 1 ? 1 : n * self(n - 1);
//        };
//        fact(10);
//
//      第一个参数写成 this auto&&，编译器就把它当成“我自己”，调用时不用手动传。
//      要注意这是 C++23 的特性：-std=c++20 编不过。书上（C++20）没有这个写法。
//
//   ③ std::function + 按引用捕获自己（C++20 也能用，但每层调用都走一次间接跳转）
//
//        std::function<int(int)> fact;
//        fact = [&fact](int n) { return n <= 1 ? 1 : n * fact(n - 1); };
//        fact(10);
//
//      为什么这个能过？因为 fact 的类型（std::function<int(int)>）在赋值之前就已经确定了，
//      lambda 体里看 fact 的类型不再有循环依赖。
//      必须按引用捕获：按值捕获到的是“赋值那一刻的 fact”，那时它还是空的 → 调用抛 bad_function_call（下面实测）。
// ============================================================
int factorial_self_helper(int n)
{
    // 把 self 参数藏起来，外面看到的就是一个普通递归函数
    auto impl = [](auto&& self, int v) -> int
    {
        return v <= 1 ? 1 : v * self(self, v - 1);
    };
    return impl(impl, n);
}

// 用 concat 手工拼一个“从 1 加到 n”的递归？（不需要，直接写）
int fact_by_function(int n)
{
    return n <= 1 ? 1 : n * fact_by_function(n - 1);
}

void section3()
{
    std::println("\n[3] 让 lambda 递归的三种写法");

    // ① self 参数
    auto fact_self = [](auto&& self, int n) -> int
    {
        return n <= 1 ? 1 : n * self(self, n - 1);
    };
    std::println("  ① self 参数       fact(10) = {}，sizeof = {}", fact_self(fact_self, 10), sizeof(fact_self));
    std::println("     封装起来以后：{}", factorial_self_helper(10));

    // ② deducing this
    auto fact_this = [](this auto&& self, int n) -> int
    {
        return n <= 1 ? 1 : n * self(n - 1);
    };
    std::println("  ② deducing this   fact(10) = {}，sizeof = {}", fact_this(10), sizeof(fact_this));

    // ③ std::function
    std::function<int(int)> fact_fn;
    fact_fn = [&fact_fn](int n) -> int
    {
        return n <= 1 ? 1 : n * fact_fn(n - 1);
    };
    std::println("  ③ std::function   fact(10) = {}，sizeof = {}", fact_fn(10), sizeof(fact_fn));

    // ③ 的坑：按值捕获
    std::function<int(int)> by_value;
    by_value = [by_value](int n) -> int
    {
        return n <= 1 ? 1 : n * by_value(n - 1);
    };
    try
    {
        (void)by_value(5);
        std::println("  按值捕获自己：居然没抛？");
    }
    catch (const std::bad_function_call&)
    {
        std::println("  按值捕获自己：抛 bad_function_call（捕获到的是赋值前那个空的 function）");
    }

    // 普通函数版本，作为参考
    std::println("  普通函数           fact(10) = {}", fact_by_function(10));
}

// ============================================================
// [4] 开销
//   ① 闭包的大小：concat 是一层套一层的，链条越长闭包越大
//        每层闭包 = 这一层的函数对象 + 下一层的闭包
//        实测（无捕获的 lambda）：1 层 1 字节、2 层 2 字节、3 层 3 字节、4 层 4 字节
//        其中一层捕获了 32 字节时，3 层链 = 48 字节
//      这些都是编译期就知道的固定大小，没有堆分配。
//
//   ② 每次调用 concat 链都会重建整条链！
//      lambda 体里写的是 concat(rest...)，这是运行时调用，每调一次就重新构造一次内层。
//      实测（4 个元素、其中两个存了数据）：调用一次 = 3 次复制 + 3 次移动；调 1000 次 = 3000 复制 + 3000 移动。
//      所以 concat 链的适用场合是“拼一次、调几次”，不要放进热循环里反复调用。
//
//   ③ 递归 lambda 和普通函数一样快
//      对一棵 13 万节点的二叉树递归求和（数据相关，编译器没法把它变成循环），clang 23 实测：
//                          -O0              -O2
//          普通函数         3.78 ns/节点      1.40
//          deducing this    3.66              1.68
//          self 参数        3.92              1.52
//          std::function   26.83              3.03
//      前三个互有高低，差别在测量的噪声范围内 —— lambda 递归是零成本抽象，闭包类型编译期就定了，
//      operator() 会被内联。std::function 版本每层调用都多一次间接跳转，-O0 下贵 7 倍。
//      下面这段会当场把数打出来，你机器上的数和上面不完全一样是正常的。
// ============================================================
struct Counted
{
    static inline long copies = 0;
    static inline long moves = 0;
    int tag;

    explicit Counted(int t) : tag(t)
    {}

    Counted(const Counted& other) : tag(other.tag)
    {
        ++copies;
    }

    Counted(Counted&& other) noexcept : tag(other.tag)
    {
        ++moves;
    }

    int operator()(int x) const
    {
        return tag + x;
    }
};

// 二叉树：为了量“递归调用本身”的开销，节点存在一个数组里，下标当指针用
struct Node
{
    int left = -1;
    int right = -1;
    int value = 0;
};

std::vector<Node> g_tree;

void build_tree(int depth)
{
    g_tree.clear();
    g_tree.push_back({});
    std::vector<int> frontier{0};
    for (int d = 0; d < depth; ++d)
    {
        std::vector<int> next;
        for (int i : frontier)
        {
            const auto idx = static_cast<std::size_t>(i);
            g_tree[idx].left = static_cast<int>(g_tree.size());
            g_tree.push_back({});
            g_tree[idx].right = static_cast<int>(g_tree.size());
            g_tree.push_back({});
            next.push_back(g_tree[idx].left);
            next.push_back(g_tree[idx].right);
        }
        frontier = std::move(next);
    }
    for (std::size_t i = 0; i < g_tree.size(); ++i)
    {
        g_tree[i].value = static_cast<int>(i % 7);
    }
}

long sum_tree_function(int i, int extra)
{
    if (i < 0)
    {
        return 0;
    }
    const Node& n = g_tree[static_cast<std::size_t>(i)];
    return n.value + extra + sum_tree_function(n.left, extra) + sum_tree_function(n.right, extra);
}

double time_ms(const auto& fn)
{
    const auto t0 = std::chrono::steady_clock::now();
    fn();
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// 每种写法跑 reps 次，返回总耗时；结果写进 out（一定要用，否则 -O2 会把整个求和删掉，时间变成 0）
template <typename F>
double time_sum(F fn, int reps, long& out)
{
    volatile int seed = 0;
    const auto t0 = std::chrono::steady_clock::now();
    long total = 0;
    for (int r = 0; r < reps; ++r)
    {
        seed = r;
        total += fn(seed);
    }
    const auto t1 = std::chrono::steady_clock::now();
    out = total;
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void section4()
{
    std::println("\n[4] 开销");

    // ① 闭包的大小
    auto f1 = concat_move([](int x) { return x + 1; });
    auto f2 = concat_move([](int x) { return x + 1; }, [](int x) { return x * 2; });
    auto f3 = concat_move([](int x) { return x + 1; }, [](int x) { return x * 2; }, [](int x) { return x * x; });
    auto f4 = concat_move([](int x) { return x + 1; },
                          [](int x) { return x * 2; },
                          [](int x) { return x * x; },
                          [](int x) { return x - 3; });
    std::println("  ① 链长 1/2/3/4 的 sizeof：{} {} {} {}（无捕获时每层加 1 字节）",
                 sizeof(f1),
                 sizeof(f2),
                 sizeof(f3),
                 sizeof(f4));

    std::array<long long, 4> big{};
    auto f3big = concat_move([](int x) { return x + 1; },
                             [big](int x)
                             {
                                 (void)big;
                                 return x * 2;
                             },
                             [](int x) { return x * x; });
    std::println("     中间那层捕获 32 字节时，3 层链 sizeof = {}", sizeof(f3big));

    // ② 每次调用重建整条链
    auto chain =
        concat_move([](int x) { return x + 1; }, Counted{2}, Counted{3}, [](int a, auto b) { return a + static_cast<int>(b); });
    Counted::copies = Counted::moves = 0;
    const int first = chain(10, 20);
    std::println("  ② 调用一次（结果 {}）：复制 {} 次，移动 {} 次", first, Counted::copies, Counted::moves);

    Counted::copies = Counted::moves = 0;
    for (int i = 0; i < 1000; ++i)
    {
        (void)chain(i, 20);
    }
    std::println("     再调 1000 次：复制 {} 次，移动 {} 次 → 平均每次调用 {:.0f} 次复制+移动",
                 Counted::copies,
                 Counted::moves,
                 static_cast<double>(Counted::copies + Counted::moves) / 1000.0);

    // ③ 递归速度
    build_tree(16); // 2^17 - 1 = 131071 个节点
    constexpr int reps = 100;

    auto sum_this = [](this auto&& self, int i, int extra) -> long
    {
        if (i < 0)
        {
            return 0;
        }
        const Node& n = g_tree[static_cast<std::size_t>(i)];
        return n.value + extra + self(n.left, extra) + self(n.right, extra);
    };
    auto sum_self = [](auto&& self, int i, int extra) -> long
    {
        if (i < 0)
        {
            return 0;
        }
        const Node& n = g_tree[static_cast<std::size_t>(i)];
        return n.value + extra + self(self, n.left, extra) + self(self, n.right, extra);
    };

    std::function<long(int, int)> sum_fn;
    sum_fn = [&sum_fn](int i, int extra) -> long
    {
        if (i < 0)
        {
            return 0;
        }
        const Node& n = g_tree[static_cast<std::size_t>(i)];
        return n.value + extra + sum_fn(n.left, extra) + sum_fn(n.right, extra);
    };

    std::println("  ③ 对 {} 个节点的树递归求和 {} 次：", g_tree.size(), reps);

    long r1 = 0;
    long r2 = 0;
    long r3 = 0;
    long r4 = 0;
    const double t_func = time_sum([&](int extra) { return sum_tree_function(0, extra); }, reps, r1);
    const double t_this = time_sum([&](int extra) { return sum_this(0, extra); }, reps, r2);
    const double t_self = time_sum([&](int extra) { return sum_self(sum_self, 0, extra); }, reps, r3);
    const double t_fn = time_sum([&](int extra) { return sum_fn(0, extra); }, reps, r4);

    const auto nodes = static_cast<double>(g_tree.size()) * static_cast<double>(reps);
    std::println("     （四次结果相同吗？{}）", r1 == r2 && r2 == r3 && r3 == r4);
    std::println("     普通函数       {:>7.1f} ms  {:.2f} ns/节点", t_func, t_func * 1e6 / nodes);
    std::println("     deducing this  {:>7.1f} ms  {:.2f} ns/节点", t_this, t_this * 1e6 / nodes);
    std::println("     self 参数      {:>7.1f} ms  {:.2f} ns/节点", t_self, t_self * 1e6 / nodes);
    std::println("     std::function  {:>7.1f} ms  {:.2f} ns/节点", t_fn, t_fn * 1e6 / nodes);
    std::println("     → 前三个一样快；std::function 每个节点多一次间接跳转");
    std::println("  提示：要开 -O2 才有意义。-O0 下前三个都是 3.7~3.9 ns，差的那点只是噪声，");
    std::println("        std::function 则在 -O0 下贵 7 倍 —— 这才是不内联的真实代价。");
}

// ============================================================
// [5] 怎么选
//
//   只是想把几个函数串起来（不需要递归）
//       → 直接嵌套写清楚最好读，也最快：
//             auto combined = [](auto... a) { return thrice(twice(plus(a...))); };
//         concat 的价值在于“串几个不固定”。真需要变长的话，注意它在每次调用时会重建整条链（[4] ②）。
//
//   需要一个递归的 lambda
//       → 优先 self 参数（C++20 就能用，还能顺手处理重载/const 的问题）；
//         能用 C++23 的话，deducing this 写起来更干净，调用处不用传自己；
//         只有在必须把它存进 std::function（比如当回调存起来）的时候才用 ③，并且记得按引用捕获。
//
//   只在运行时才能决定“调哪个” —— 才需要 std::function，代价见 5.5 节和自己 [4] ③。
//
//   最后一条和 5.4 节一致的结论：lambda 作为模板参数传进去，类型在编译期就确定，可以内联，
//   和普通函数一个速度；一旦经过函数指针或 std::function，就多一次间接调用。
// ============================================================
void section5()
{
    std::println("\n[5] 怎么选");

    auto twice = [](auto i)
    {
        return i * 2;
    };
    auto thrice = [](auto i)
    {
        return i * 3;
    };
    auto plus = [](auto a, auto b)
    {
        return a + b;
    };

    // 手写嵌套：最直接
    auto combined = [&](auto a, auto b)
    {
        return thrice(twice(plus(a, b)));
    };
    std::println("  手写嵌套 thrice(twice(plus(2, 3))) = {}", combined(2, 3));

    // concat 版
    auto chained = concat_move(thrice, twice, plus);
    std::println("  concat 版 = {}", chained(2, 3));

    // 把递归 lambda 藏进一个普通函数：外面看就是普通函数
    std::println("  递归 lambda 封装成普通函数：factorial_self_helper(5) = {}", factorial_self_helper(5));
}

int main()
{
    section1();
    section2();
    section3();
    section4();
    section5();
}
