// 第 5 章 5.5 std::function —— 练习
// 编译：clang++ -std=c++23 -Wall -Wextra -Wpedantic -Wconversion
// -Wsign-conversion -Wshadow -Wshadow-all std_function_exercise.cpp -o
// std_function_exercise.exe
//       g++     -std=c++23 -Wall -Wextra -Wpedantic -Wconversion
//       -Wsign-conversion -Wshadow std_function_exercise.cpp -o
//       std_function_exercise.exe -lstdc++exp
// 运行时检查：补完 TODO，编译运行，所有行都显示“通过”就说明做对了。
// 警告选项加强了：上面两行都要 0 个警告。提示：lambda
// 参数和外面的局部变量同名时，g++ 的 -Wshadow 和 clang 的 -Wshadow-all
// 都会警告，起名字时注意。 先看示例 std_function.cpp 的
// [2]（能装什么）、[3]（悄悄的类型转换）、[5]（空的）、[6]（复制）、[7]（Button）。
#include <cstddef>
#include <functional>
#include <print>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

void check(bool ok, std::string_view name)
{
    std::println("{} {}", ok ? "通过" : "失败", name);
}

// ============================================================
// 练习 1：预测结果（先自己想，把答案填进 ans_ 变量，再运行看对不对）
// ============================================================
int ans_p1 = 2;  // TODO：P1 f(5) 返回几
int ans_p2 = 3;  // TODO：P2 最后那次 g(1) 返回几
int ans_p3 = 60; // TODO：P3 三个函数对 10 调用的结果加起来是几
int ans_p4 = 0;  // TODO：P4 能不能构造（能填 1，不能填 0）
int ans_p5 = 1;  // TODO：P5 调用空的 std::function 时，有没有抛出
// std::bad_function_call（有填 1，没有填 0）

void test1()
{
    {
        // P1：注意 lambda 返回的是 double，std::function 返回的是 int
        std::function<int(int)> f = [](int v)
        {
            return v / 2.0;
        };
        check(f(5) == ans_p1, "练习 1：P1");
    }
    {
        // P2
        std::function<int(int)> f = [n = 0](int x) mutable
        {
            return n += x;
        };
        (void)f(1);
        (void)f(1);
        auto g = f;
        (void)f(1);
        check(g(1) == ans_p2, "练习 1：P2");
    }
    {
        // P3：每个 lambda 按值捕获了循环里那一次的 i
        std::vector<std::function<int(int)>> fs;
        for (int i = 1; i <= 3; ++i)
        {
            fs.push_back([i](int x) { return x * i; });
        }
        int sum = 0;
        for (const auto& f : fs)
        {
            sum += f(10);
        }
        check(sum == ans_p3, "练习 1：P3");
    }
    {
        // P4：std::function<void(int)> 能不能用一个“参数是 const std::string&”的
        // lambda 构造？
        auto takes_string = [](const std::string&)
        {};
        check(ans_p4 == (std::is_constructible_v<std::function<void(int)>, decltype(takes_string)> ? 1 : 0), "练习 1：P4");
    }
    {
        // P5
        std::function<void()> empty;
        int threw = 0;
        try
        {
            empty();
        }
        catch (const std::bad_function_call&)
        {
            threw = 1;
        }
        check(threw == ans_p5, "练习 1：P5");
    }
}

// ============================================================
// 练习 2：自己写
//   ① make_ops()：返回一个 std::vector<std::function<int(int, int)>>，按顺序装
//   4 个“两个 int 算出一个 int”的东西：
//        [0] 加法：用一个 lambda
//        [1] 减法：用标准库的函子 std::minus<int>{}（在 <functional> 里，(a, b)
//        返回 a - b）
//        [2] 乘法：用下面已经写好的普通函数
//        multiply（直接写函数名）
//        [3] 较大值：用一个 lambda
//      检查会算 ops[k](7, 3)，期望 10 4 21 7。
//
//   ② compose(f, g)：返回一个 std::function<int(int)>，它算 f(g(x))（先 g 再f）。
//      f、g 是按值传进来的参数，compose 返回以后它们就没了 —— 所以 lambda
//      要怎么捕获它们？（5.1 节 [6]，5.3 节 [4]）
//      想省一次复制，可以用初始化捕获把它们移动进去。
//      注意：[f = std::move(f)] 这种“新成员和参数同名”的写法很常见，但 clang 的
//      -Wshadow-all 会警告
//        warning: declaration shadows a local variable
//        [-Wshadow-uncaptured-local]
//      给新成员换个名字就没有警告了（g++ 的 -Wshadow 不报这一种）。
//
//   ③ TaskQueue：一个存“以后再执行的任务”的类。
//        add(task)：把一个 std::function<void()> 存起来
//        run_all()：按添加的顺序执行所有任务，返回执行了几个（int），然后清空队列
//        size()：现在存了几个（std::size_t）
//      注意：可能会 add 一个空的
//      std::function（检查里有），空的不执行、也不计数（示例 [5]）。
// ============================================================
int multiply(int a, int b)
{
    return a * b;
}

std::vector<std::function<int(int, int)>> make_ops()
{
    // 改动（补充，开销）：return {a, b, c, d}; 会先把四个元素构造成 initializer_list 的临时数组，
    //   再从数组复制进 vector —— 每个元素被构造两次。实测（-O0，其中一个 lambda 捕获 32 字节）：
    //   这样写 3 次堆分配；改成 ops.reserve(4) + emplace_back 是 2 次。
    //   这四个里三个是空的、复制几乎免费，所以这里无所谓；元素大或者复制要分配时才值得换写法。
    return {
        [](int a, int b) -> int { return a + b; },
        std::minus<int>{},
        multiply,
        [](int a, int b) -> int { return a > b ? a : b; }
    };
}

std::function<int(int)> compose(std::function<int(int)> f, std::function<int(int)> g)
{
    return {[f_lambda = std::move(f), g_lambda = std::move(g)](int x) -> int { return f_lambda(g_lambda(x)); }};
}

class TaskQueue
{
    std::vector<std::function<void()>> tasks_{};

public:
    // 改动（开销）：push_back(task) 复制了一份 std::function —— 复制连里面的目标一起复制，目标在堆上时就是一次新的分配。
    //   实测（-O0，捕获 32 字节的 lambda，两个编译器一样）：push_back(task) 3 次堆分配，push_back(std::move(task)) 2 次。
    //   差的 1 次就是这份多余的复制。按值收参数本身在调用处已经拷过一次，改成 add(std::function<void()>&&) 还能再省一次。
    void add(std::function<void()> task)
    {
        tasks_.push_back(std::move(task));
    }

    int run_all()
    {
        int sum{0};
        for (const auto& task : tasks_)
        {
            if (task)
            {
                task();
                ++sum;
            }
        }
        tasks_.clear();
        return sum;
    }

    std::size_t size() const
    {
        return tasks_.size();
    }
};

void test2()
{
    auto ops = make_ops();
    bool sizes_ok = ops.size() == 4;
    check(sizes_ok && ops[0](7, 3) == 10 && ops[1](7, 3) == 4 && ops[2](7, 3) == 21 && ops[3](7, 3) == 7,
          "练习 2 ①：ops[k](7, 3) → 10 4 21 7");
    check(sizes_ok && ops[3](-1, -5) == -1, "练习 2 ①：max(-1, -5) = -1");

    auto inc = [](int v)
    {
        return v + 1;
    };
    auto dbl = [](int v)
    {
        return v * 2;
    };
    auto inc_then_dbl = compose(dbl, inc);
    auto dbl_then_inc = compose(inc, dbl);
    check(inc_then_dbl && inc_then_dbl(5) == 12, "练习 2 ②：compose(dbl, inc)(5) = dbl(inc(5)) = 12");
    check(dbl_then_inc && dbl_then_inc(5) == 11, "练习 2 ②：compose(inc, dbl)(5) = inc(dbl(5)) = 11");
    auto three = compose(compose(inc, inc), inc);
    check(three && three(0) == 3, "练习 2 ②：compose 可以套 compose：0 加三次 1 = 3");

    std::vector<int> log;
    TaskQueue q;
    q.add([&log] { log.push_back(1); });
    q.add({});
    q.add([&log] { log.push_back(2); });
    check(q.size() == 3, "练习 2 ③：add 了 3 个（包括一个空的），size() = 3");
    int ran = q.run_all();
    check(ran == 2 && log == std::vector<int>{1, 2}, "练习 2 ③：run_all 跳过空的，按顺序执行 2 个");
    check(q.size() == 0 && q.run_all() == 0 && log.size() == 2, "练习 2 ③：执行完清空，再 run_all 什么都不做");
}

// ============================================================
// 练习 3：找 bug（两处，每处只改一个地方，别的不要动）
//   ① make_scaler(k)：返回一个“把 x 乘以 k”的函数。make_scaler(1.5)(3.0)
//   应该是 4.5，现在是 4。
//   再看 make_scaler(0.5)(3.0)：应该是 1.5，现在是 1。
//   编译器（就算开了 -Wconversion）一个警告都没有。错在哪一行？（示例 [3]）
//   ② notify_all：依次调用每个监听者。listeners 里可能有空的
//   std::function，现在一遇到空的程序就出错了。
// ============================================================
using Scaler = std::function<double(double)>;

Scaler make_scaler(double k)
{
    return [k](double x)
    {
        return x * k;
    };
}

int notify_all(const std::vector<std::function<void(int)>>& listeners, int value)
{
    int notified = 0;
    for (const auto& listener : listeners)
    {
        if (listener)
        {
            listener(value);
            ++notified;
        }
    }
    return notified;
}

void test3()
{
    check(make_scaler(1.5)(3.0) == 4.5, "练习 3 ①：make_scaler(1.5)(3.0) = 4.5");
    check(make_scaler(0.5)(3.0) == 1.5, "练习 3 ①：make_scaler(0.5)(3.0) = 1.5");

    int total = 0;
    std::vector<std::function<void(int)>> listeners{
        [&total](int v) { total += v; },
        {},
        [&total](int v) { total += v * 10; },
    };
    int notified = -1;
    try
    {
        notified = notify_all(listeners, 2);
    }
    catch (const std::bad_function_call&)
    {
        std::println("    （notify_all 抛出了 std::bad_function_call）");
    }
    check(notified == 2 && total == 22, "练习 3 ②：跳过空的，通知 2 个，total = 2 + 20 = 22");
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
// 1. (a) 示例 [1] 里 push_c(d)、push_c(l)、push_c(v)
// 是三个不同的类型，为什么放不进 std::vector<某一个 lambda 类型>，
//        却能放进 std::vector<std::function<void(int)>>？std::function
//        里面存了什么，让它们“看起来是同一个类型”？
// 你的答案：不包装的情况下，这三个在编译器那里是三个不同的类型。一个怎么调用的指针吧。
// 改动（补充）：前半句对，后半句只说到了一半。std::function<void(int)> 里大致存三样东西（示例 [4]）：
//   · 目标的一份拷贝（小的放内部缓冲区，大的放堆上）
//   · 一个“怎么调用这个目标”的函数指针
//   · 一个“怎么复制 / 销毁这个目标”的函数指针
//   这三样在构造函数（一个模板）里一次性填好，模板参数就是那个具体的 lambda 类型。填完以后外面只剩
//   std::function<void(int)>，vector “只能装一种类型”的要求就满足了。lambda 的类型没有消失，只是被藏在里面，
//   调用时通过函数指针找回来。
//    (b) 示例 [4]：捕获 24 字节时，libc++ 不分配堆内存，libstdc++ 分配 1
//    次。这说明了什么？
//        为什么 std::function 会需要在堆上分配，而 lambda 本身从来不需要？
// 你的答案：各个库的实现不一样。lambda编译器一般可以内联。
// 改动（补充）：方向对，但“为什么非得在堆上”还没说到。关键在于：std::function 是一个固定大小的类型
//   （libc++ 48 字节、libstdc++ 32 字节），却要能装下任意大小的可调用对象。装不下时只能 new 一块放进堆里 ——
//   这是类型擦除的代价，跟 lambda 本身没关系。lambda 对象的大小在编译时就定了，就是一个普通的类对象，
//   和别的局部变量一样在栈上；只有它自己捕获了堆上的东西（string、vector……）时才会有堆分配。
//   “多大以内不分配”是每个库自己定的：
//     libc++    ：目标 ≤ 24 字节，而且复制不抛异常 → 放内部缓冲区
//     libstdc++ ：目标 ≤ 16 字节                    → 放内部缓冲区
//
// 2. void add_twice(Button& b, std::function<void()> h)
//    {
//        b.add_handler(std::move(h));
//        b.add_handler(std::move(h));
//    }
//    (a) 第二次 add_handler 收到的 h 是什么状态？在 libc++ 和 libstdc++
//    上，click() 的效果可能有什么不同？（示例 [5]）
// 你的答案：有效但未指定，会抛出bad_function_call。
// 改动（补充）：前半句完全对；后半句只对一半。实测（clang 23 / g++ 16）：
//   · libstdc++：移动后 h 一律变空 → 第二次存进去的是空 function → click() 里 if (h) 跳过它；
//     没写检查的话调用会抛 std::bad_function_call
//   · libc++：目标“小”（≤ 24 字节）而且复制不抛异常时，移动其实是复制一份，h 原封不动、还非空 →
//     第二次存进去的是完整副本，点击照常执行，效果和第一次一样；
//     目标更大或复制可能抛时，只是把堆上的指针搬走，h 变空 → 和 libstdc++ 一样抛异常
//   libc++ 的这条规则在它的头文件里：function.h 用 is_nothrow_copy_constructible 决定要不要放进缓冲区，
//   而移动构造函数对缓冲区里的目标是调 __clone（复制），对堆上的目标才偷指针。
//   同一个函数在两个库上表现不同，标准允许（“有效但未指定”就是留给实现的空间），所以这种写法不能依赖。
//    (b) 怎么改才能让两次都确定地加进同一个处理函数？只改一行。
// 你的答案：改一个复制。
// 改动（补充）：思路对，但要注意改哪一行 —— 只把第二行改成 b.add_handler(h) 仍然是错的：
//   第一行 std::move(h) 之后 h 已经被搬空，再拷它，拷到的还是空 function。
//   要确定地加两次，就得在搬之前先留一份，或者干脆都不搬：
//       auto copy = h;
//       b.add_handler(std::move(h));
//       b.add_handler(std::move(copy));
//     —— 或者更简单：
//       b.add_handler(h);
//       b.add_handler(h);
//   后者多一次复制（h 一直活着），前者一共两份目标、没有多余复制。
//
// 3. (a) 练习 3 ① 里，为什么开了 -Wconversion 编译器也不警告 double → int？
//        如果你把 lambda 改成 [k](double x) -> int { return x * k;},
//        编译器会不会警告？为什么？（可以试一试再回答）
// 你的答案：默认不警告标准库内部。会，写明lambda返回类型了。
// 改动（补充）：两点都对，实测确认。写成 -> int 以后，转换从 <functional> 内部搬到了你自己 lambda 的
//   return 语句里，编译器看得见，两个编译器都报：
//     clang：warning: implicit conversion turns floating-point number into integer: 'double' to 'int' [-Wfloat-conversion]
//     g++  ：warning: conversion from 'double' to 'int' may change value [-Wfloat-conversion]
//   这正好说明 ① 的 bug 本质：错的不是 lambda，是别名写成了 function<int(double)>；转换被藏进了标准库里，
//   编译器就不再帮你看。
//   （真正修的是别名，你已经改成 function<double(double)> 了。写 -> int 只是验证用的对照实验。）
//    (b) 5.1 节的 call_twice(auto f) 和一个参数是 std::function<void()> 的
//    call_twice，调用一个 lambda 时，
//        后者多做了哪些事？什么情况下值得用后者？
// 你的答案：可能要分配堆内存，需要类型擦除。
// 改动（补充）：主要代价抓到了，再补三条（示例 [4] [7]）：
//   · sizeof：空 lambda 1 字节，std::function<void()> libc++ 48 字节、libstdc++ 32 字节
//   · 每次调用都是通过函数指针的间接调用，编译器看不到具体调的是谁，一般没法内联；
//     模板参数里的 lambda 每个都是独立类型，整个人可以展开进去
//   · 装进去的目标必须能复制（带 unique_ptr 的 lambda 装不进去），而且错误从“编译期的类型不对”
//     挪到了“运行期的 bad_function_call”
//   值得用的场合：要存起来以后再调用（成员变量、容器、5.9 的跳转表），或者接口放在 .cpp 里实现、写不成模板。
//   只是“马上调用一下”的参数，用模板 / auto 参数就够了。
// ============================================================
