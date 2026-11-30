// 第 5 章 5.5 std::function：把“各种不同类型的可调用对象”装进同一个类型
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wshadow-all std_function.cpp -o
// std_function.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow std_function.cpp -o std_function.exe
//       -lstdc++exp
//
// 文件结构：[1] 到 [7] 从上到下排列，每个编号只出现一次。
//   每一节里依次是：说明、这一节用到的类和函数、一个 sectionN() 函数（运行这一节）。main 依次调用 section1() 到 section7()。
//
// ============================================================
// 问题：5.1 节说过，每个 lambda 都是一个独立的类型，而且写不出名字。那下面这些事怎么办？
//   · 把三个不同的 lambda 放进同一个 vector（vector 只能装一种类型）
//   · 类里有个成员“点击按钮时要调用的函数”，成员的类型要写什么？
//   · 普通函数（不是模板）的参数要接收“随便一个回调”
//
// 答案：std::function<返回类型(参数类型...)>，在 <functional> 里。
//   std::function<void(int)> 的意思是“任何能用一个 int 调用的东西”。
//   lambda、普通函数、函子、成员函数……只要能这样调用，都能装进去，装进去以后它们的类型都是 std::function<void(int)>。
//   这种“把不同类型藏起来，只留下一个统一的接口”的技术叫类型擦除（type erasure）。
//
//   [1] 书上的例子：三个容器、三个 lambda、装进同一个 vector
//   [2] 哪些东西能装进去：签名不需要完全一样，只要“能这样调用”
//   [3] 坑：装进去时的类型转换是悄悄发生的，-Wconversion 也看不到
//   [4] 它是怎么做到的：类型擦除、大小、什么时候要分配堆内存
//   [5] 空的 std::function：调用会抛异常；被移动以后是什么状态
//   [6] 复制：复制的是整个目标（包括状态）；要求目标能复制；C++23 的 move_only_function
//   [7] 什么时候用 std::function，什么时候用模板 / auto 参数；std::bind 和 lambda
//
// 书上的错误：
//   · vector<std::function<vector(int)>>：签名写错了，应该是 std::function<void(int)>（push_back 返回 void）
//   · push_c(1)、print_c(1)：OCR 把字母 l（list 的变量名）认成了数字 1
//   · print_c 用 format("{}", i) 不加空格，打印出来是 0123456789，不是书上的 0 1 2 …；第三行还少了一个 7
//   · “std::function 允许在同一个容器中存储具有不同签名的函数”：不对。容器里的元素类型是同一个 std::function<签名>，
//     装进去的东西签名可以“兼容”（[2]），但 std::function 本身只有一个签名
//   · “函数构造函数……将其引用存储为函数目标”：不对，存的是一份拷贝（[6] 验证）
// ============================================================
#include <array>
#include <cstddef>
#include <cstdlib>
#include <deque>
#include <functional>
#include <list>
#include <memory>
#include <new>
#include <print>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// 统计 new 的次数（[4] 用）。替换全局的 operator new 是标准允许的：整个程序里所有 new 都会走到这里
//   两个 operator delete 前面的 [[gnu::noinline]]：不加的话 g++ -O2 会把 delete 内联进去，然后误报
//     warning: 'void free(void*)' called on pointer returned from a mismatched allocation function [-Wmismatched-new-delete]
//   （它以为 free 释放的是 new 出来的内存。其实我们的 new 就是用 malloc 分配的，配对是对的。）
static int g_allocs = 0;

void* operator new(std::size_t n)
{
    ++g_allocs;
    if (void* p = std::malloc(n))
    {
        return p;
    }
    throw std::bad_alloc{};
}

[[gnu::noinline]] void operator delete(void* p) noexcept
{
    std::free(p);
}

[[gnu::noinline]] void operator delete(void* p, std::size_t) noexcept
{
    std::free(p);
}

// ============================================================
// [1] 书上的例子（改正以后）
//   push_c 是一个 lambda，接收一个容器的引用，返回另一个 lambda：“往这个容器里 push_back”。
//     push_c(d) 返回的 lambda 捕获了 d 的引用；push_c(l)、push_c(v) 同理。
//   push_c 的参数是 auto&，所以它是模板：用 deque、list、vector 调用，返回的是三个不同类型的 lambda。
//   三个不同类型放不进同一个 vector —— 但它们都“能用一个 int 调用，返回 void”，所以都能转成 std::function<void(int)>。
//
//   注意：这三个 lambda 按引用捕获了 d、l、v，所以 consumers 不能比这三个容器活得久（5.1 节 [6]）。
// ============================================================
void print_c(const auto& c)
{
    std::print(" ");
    for (const auto& i : c)
    {
        std::print(" {}", i);
    }
    std::println("");
}

void section1()
{
    std::println("[1] 书上的例子");

    std::deque<int> d;
    std::list<int> l;
    std::vector<int> v;

    auto push_c = [](auto& container)
    {
        return [&container](auto value)
        {
            container.push_back(value);
        };
    };

    std::println("  push_c(d) 和 push_c(v) 是同一个类型吗？{}", std::is_same_v<decltype(push_c(d)), decltype(push_c(v))>);

    const std::vector<std::function<void(int)>> consumers{push_c(d), push_c(l), push_c(v)};
    for (const auto& consume : consumers)
    {
        for (int i = 0; i < 10; ++i)
        {
            consume(i);
        }
    }
    print_c(d);
    print_c(l);
    print_c(v);
}

// ============================================================
// [2] 哪些东西能装进 std::function<R(Args...)>
//   规则只有一条：用 Args... 能调用它，而且结果能转换成 R（R 是 void 时，结果直接丢掉）。
//   所以签名不需要一模一样。对 std::function<void(int)>：
//
//     装进去的东西                         能不能   原因
//     ----------------------------------   ------   ----------------------------------------
//     [](int) {}                           能       正好
//     [](double) {}                        能       int 能转成 double
//     [](long, int = 0) {}                 能       int 能转成 long；第二个参数有默认值，所以参数个数不同也能调用
//     [](int) { return std::string{}; }    能       返回类型是 void，结果被丢掉
//     [](std::string) {}                   不能     int 转不成 string
//         clang：error: no viable conversion from '(lambda at ...)' to 'std::function<void (int)>'
//         g++  ：error: conversion from '...<lambda(std::string)>' to non-scalar type 'std::function<void(int)>' requested
//
//   除了 lambda，还能装：
//     普通函数         std::function<int(int)> f = twice;
//     函子             std::function<int(int)> f = Doubler{};
//     成员函数指针     std::function<int(const Calc&, int)> f = &Calc::add;   对象当第一个参数：f(c, 4) 就是 c.add(4)
//   另外 C++17 起可以让编译器推导签名：std::function g = [](int x) { return x + 1; };  推导出 std::function<int(int)>
// ============================================================
int twice(int x)
{
    return x * 2;
}

struct Doubler
{
    int operator()(int x) const
    {
        return x * 2;
    }
};

struct Calc
{
    int base = 10;

    int add(int x) const
    {
        return base + x;
    }
};

void section2()
{
    std::println("\n[2] 哪些东西能装进去");

    std::vector<std::function<void(int)>> handlers;
    handlers.emplace_back([](int x) { std::println("    [](int)：{}", x); });
    handlers.emplace_back([](double x) { std::println("    [](double)：{}", x); });
    handlers.emplace_back([](long x, int y = 0) { std::println("    [](long, int = 0)：{} {}", x, y); });
    handlers.emplace_back([](int) { return std::string("返回值被丢掉"); });
    std::println("  四个签名不同的 lambda 都装进了 vector<function<void(int)>>，用 7 调用每一个：");
    for (const auto& h : handlers)
    {
        h(7);
    }

    std::function<int(int)> from_function = twice;
    std::function<int(int)> from_functor = Doubler{};
    std::function<int(const Calc&, int)> from_member = &Calc::add;
    Calc c;
    std::println("  普通函数 {}，函子 {}，成员函数 {}", from_function(21), from_functor(21), from_member(c, 4));

    std::function deduced = [](int x)
    {
        return x + 1;
    };
    std::println("  CTAD 推导出 function<int(int)> 吗？{}", std::is_same_v<decltype(deduced), std::function<int(int)>>);
}

// ============================================================
// [3] 坑：装进去时的类型转换是悄悄发生的
//   [2] 说了，只要“能转换”就能装进去。这意味着 double → int 这种会丢数据的转换也被允许：
//
//       std::function<int(int)> half = [](int v) { return v * 1.5; };    lambda 返回 double，function 返回 int
//       half(3)  →  4（4.5 被截断）
//
//       std::function<int(double)> as_int = [](int v) { return v; };     参数 double 先转成 int
//       as_int(2.7)  →  2
//
//   这个文件用 -Wconversion 编译，0 个警告。为什么？因为真正做转换的代码在标准库的头文件 <functional> 里，
//   编译器默认不对“系统头文件”里的代码报警告。同样的转换写在你自己的代码里就会警告：
//       double d = 2.9;  int t = d;
//         clang：warning: implicit conversion turns floating-point number into integer: 'double' to 'int' [-Wfloat-conversion]
//         g++  ：warning: conversion from 'double' to 'int' may change value [-Wfloat-conversion]
//   所以用 std::function 时，签名要自己写对，编译器帮不上忙。
// ============================================================
void section3()
{
    std::println("\n[3] 悄悄发生的类型转换");

    std::function<int(int)> half = [](int v)
    {
        return v * 1.5;
    };
    std::function<int(double)> as_int = [](int v)
    {
        return v;
    };
    std::println("  function<int(int)> 装 [](int v) {{ return v * 1.5; }}：half(3) = {}（4.5 被截断）", half(3));
    std::println("  function<int(double)> 装 [](int v) {{ return v; }}：as_int(2.7) = {}", as_int(2.7));
    std::println("  -Wconversion 对这两行没有任何警告");
}

// ============================================================
// [4] 它是怎么做到的
//   std::function 内部大概是这样（简化）：
//
//       std::function<int(int)>
//       ┌──────────────────────────────┐
//       │ 一块小缓冲区（放小的目标）     │ ← 目标够小就直接放在这里
//       │ 或者：指向堆上目标的指针       │ ← 目标太大就 new 一块放进去
//       │ 一个“怎么调用它”的函数指针    │ ← 调用时通过它间接跳过去
//       └──────────────────────────────┘
//
//   每种目标类型，编译器在构造的时候生成一段“调用这种类型”的代码，把地址存起来。
//   之后不管里面是什么，调用的方式都一样：通过那个指针跳过去。外面看不到目标的真实类型，这就是“擦除”。
//
//   代价：
//     · 本身就不小：sizeof(std::function<int(int)>) libc++ 48 字节，libstdc++ 32 字节（一个空 lambda 只有 1 字节）
//     · 每次调用都是间接调用，编译器一般没法内联（5.4 节 [1] 说过，直接传 lambda 给模板就可以内联）
//     · 目标太大时要在堆上分配。下面实测（用替换的 operator new 计数），捕获 n 个 8 字节的数据：
//
//         捕获的大小     libc++（clang）   libstdc++（g++）
//         ------------   ---------------   ----------------
//         0（空 lambda）  不分配            不分配
//         8 字节          不分配            不分配
//         16 字节         不分配            不分配
//         24 字节         不分配            分配 1 次
//         32 字节         分配 1 次         分配 1 次
//         函数指针        不分配            不分配
//
//       “多大以内不分配”标准没规定，这叫小对象优化（small buffer optimization），每个库自己定
//
//       上表是不开优化（-O0）的结果。用 g++ -O2 编译，32 字节那行也显示 0 次：new 出来、用完又 delete 掉的内存，
//       标准允许编译器把这一对 new/delete 整个省掉（allocation elision），g++ 这里就省掉了。clang -O2 没省，还是 1 次。
//       所以“数分配次数”这种实验要在 -O0 下做。
// ============================================================
template <typename F>
int allocs_when_wrapping(F f)
{
    int before = g_allocs;
    std::function<int(int)> wrapped = std::move(f);
    int after = g_allocs;
    (void)wrapped(0);
    return after - before;
}

void section4()
{
    std::println("\n[4] 它是怎么做到的");

    std::println("  sizeof(std::function<int(int)>) = {}，sizeof(空 lambda) = {}",
                 sizeof(std::function<int(int)>),
                 sizeof([] {}));

    std::array<long long, 1> c8{};
    std::array<long long, 2> c16{};
    std::array<long long, 3> c24{};
    std::array<long long, 4> c32{};
    std::println("  捕获 0 字节：分配 {} 次", allocs_when_wrapping([](int x) { return x; }));
    std::println("  捕获 8 字节：分配 {} 次", allocs_when_wrapping([c8](int x) { return x + static_cast<int>(c8[0]); }));
    std::println("  捕获 16 字节：分配 {} 次", allocs_when_wrapping([c16](int x) { return x + static_cast<int>(c16[0]); }));
    std::println("  捕获 24 字节：分配 {} 次", allocs_when_wrapping([c24](int x) { return x + static_cast<int>(c24[0]); }));
    std::println("  捕获 32 字节：分配 {} 次", allocs_when_wrapping([c32](int x) { return x + static_cast<int>(c32[0]); }));
    std::println("  函数指针：分配 {} 次", allocs_when_wrapping(twice));
}

// ============================================================
// [5] 空的 std::function
//   默认构造的 std::function 里面什么都没有：
//     · 转成 bool 是 false，和 nullptr 比较相等
//     · 调用它会抛出 std::bad_function_call 异常（不是未定义行为，这点比空函数指针好）
//       what() 的文字两个库不一样：libc++ "std::bad_function_call"，libstdc++ "bad_function_call"
//   所以存回调的类，调用前先检查：if (on_click) { on_click(); }
//
//   被移动以后（auto g = std::move(f);）f 是什么状态？标准只说“有效但未指定”。实测两个库不一样，
//   而且 libc++ 还要分情况：
//     libstdc++：一律变空（!f == true）
//     libc++：目标“小”而且复制不抛异常 → 还留在内部缓冲区里，移动时其实是复制一份，f 原封不动（!f == false）；
//             目标更大或者复制可能抛 → 放在堆上，移动只是把指针交出去，f 变空（!f == true）
//   libc++ 的规则在它的头文件里能看到（__functional/function.h）：放进缓冲区要满足
//     sizeof(目标) <= 3 * sizeof(void*) && is_nothrow_copy_constructible_v<目标>，
//   而移动构造函数对缓冲区里的目标调用的是 __clone（也就是复制），只有堆上的目标才偷指针。
//   实测（本文件 [5] 用的是无捕获的 lambda，1 字节、平凡复制 → 留在缓冲区）：捕获 24 字节的 std::array
//   移动后仍非空；捕获 32 字节的 array、std::string、std::vector、复制会抛异常的小结构体，移动后都变空。
//   所以被移动以后的 std::function 不要再调用，要用就先重新赋值。
// ============================================================
void section5()
{
    std::println("\n[5] 空的 std::function");

    std::function<int(int)> empty;
    std::println("  默认构造：bool 是 {}，== nullptr 是 {}", static_cast<bool>(empty), empty == nullptr);
    try
    {
        (void)empty(1);
    }
    catch (const std::bad_function_call& e)
    {
        std::println("  调用空的：抛出 std::bad_function_call，what() = \"{}\"", e.what());
    }

    std::function<int(int)> f = [](int x)
    {
        return x;
    };
    std::function<int(int)> g = std::move(f);
    std::println("  被移动以后 f 是空的吗？{}（这一行两个库不一样）", !f);
    std::println("  g(5) = {}", g(5));
}

// ============================================================
// [6] 复制
//   ① 复制 std::function 会复制里面的目标，包括目标的状态（书上说存的是“引用”，不对）：
//        std::function<int(int)> f = [n = 0](int x) mutable { return n += x; };
//        auto g = f;           ← g 里有一份独立的 n
//        f(5) → 5，g(1) → 1，f(5) → 10      两个各算各的
//      想共享状态，就让 lambda 按引用捕获一个外面的变量
//
//   ② 因为要能复制，装进去的目标也必须能复制。装 unique_ptr 的 lambda（5.3 节 [4]）不能复制，所以装不进去：
//        clang：error: call to implicitly-deleted copy constructor of '(lambda at ...)'
//        g++  ：error: static assertion failed: std::function target must be copy-constructible
//      C++23 新增了 std::move_only_function：只能移动、不能复制，所以能装这种 lambda。
//      但只有 libstdc++ 实现了，libc++ 到现在（clang 23）还没有，连 -std=c++2c 都没有。下面用 #ifdef 检查。
//      C++26 还会有 std::copyable_function、std::function_ref：libstdc++ 用 -std=c++26 已经有了，libc++ 也没有。
//
//   ③ 一个坑：std::function 的 operator() 是 const 成员函数，但它调用的目标可以是 mutable lambda。
//      所以一个 const std::function 每次调用的结果可以不一样：
//        const std::function<int()> counter = [n = 0]() mutable { return ++n; };
//        counter() → 1，counter() → 2      明明是 const，状态还是变了
// ============================================================
void section6()
{
    std::println("\n[6] 复制");

    std::function<int(int)> f = [n = 0](int x) mutable
    {
        return n += x;
    };
    auto g = f;
    int f1 = f(5);
    int g1 = g(1);
    int f2 = f(5);
    std::println("  auto g = f; 之后 f(5) → {}，g(1) → {}，f(5) → {}（各算各的）", f1, g1, f2);

    int shared = 0;
    std::function<void()> add_shared = [&shared]
    {
        ++shared;
    };
    auto copy = add_shared;
    add_shared();
    copy();
    std::println("  按引用捕获的话，两份共享同一个变量：shared = {}", shared);

#ifdef __cpp_lib_move_only_function
    std::move_only_function<int()> owner = [p = std::make_unique<int>(42)]
    {
        return *p;
    };
    std::println("  move_only_function 装 unique_ptr：{}（这个库实现了 move_only_function）", owner());
#else
    std::println("  这个库没有 std::move_only_function（libc++ 还没实现）");
#endif

    const std::function<int()> counter = [n = 0]() mutable
    {
        return ++n;
    };
    int c1 = counter();
    int c2 = counter();
    std::println("  const std::function 里装 mutable lambda：{} {}（const 也拦不住）", c1, c2);
}

// ============================================================
// [7] 什么时候用 std::function
//   只是“马上调用一下”的参数 → 用模板或 auto 参数（5.1 节 [1] 的 call_twice）：
//       没有类型擦除、没有堆分配、可以内联
//   要“存起来以后再调用”，而且事先不知道是哪种可调用对象 → std::function：
//       · 类的成员（回调、事件处理器）
//       · 装进容器（[1]，以及 5.9 节的跳转表）
//       · 不想（或不能）写成模板的函数参数，比如要放在 .cpp 里实现的接口
//
//   书上用 std::bind 把成员函数和对象绑在一起：
//       std::function<void()> h = std::bind(&Hello::greeting, &bob);
//   现在一般直接写 lambda，更清楚，也不用记 std::placeholders::_1 这些：
//       std::function<void()> h = [&bob] { bob.greeting(); };
//   C++20 还有 std::bind_front(&Calc::add, &c)：只绑定前面的参数，后面的照常传。
// ============================================================
class Button
{
    std::vector<std::function<void()>> on_click_;

public:
    void add_handler(std::function<void()> handler)
    {
        on_click_.push_back(std::move(handler));
    }

    void click() const
    {
        for (const auto& handler : on_click_)
        {
            if (handler)
            {
                handler();
            }
        }
    }
};

struct Hello
{
    void greeting() const
    {
        std::println("    Hello Bob");
    }
};

void section7()
{
    std::println("\n[7] 什么时候用 std::function");

    int clicks = 0;
    Button button;
    button.add_handler([&clicks] { ++clicks; });
    button.add_handler([] { std::println("    按钮被点击了"); });
    button.add_handler({}); // 一个空的 std::function，click() 里检查过所以不会抛异常
    button.click();
    button.click();
    std::println("  点击两次，clicks = {}", clicks);

    Hello bob{};
    std::function<void()> by_bind = std::bind(&Hello::greeting, &bob);
    std::function<void()> by_lambda = [&bob]
    {
        bob.greeting();
    };
    std::println("  std::bind 和 lambda 效果一样：");
    by_bind();
    by_lambda();

    Calc c;
    auto add_to_c = std::bind_front(&Calc::add, &c);
    std::println("  std::bind_front(&Calc::add, &c)(5) = {}", add_to_c(5));
}

int main()
{
    section1();
    section2();
    section3();
    section4();
    section5();
    section6();
    section7();
}
