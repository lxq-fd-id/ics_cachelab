/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

void solve(void)
{
    int b = 0;
    int s;
    int E = 1;
    int write_allocate;
    int n, i, all_hit;
    uint32_t stride;

    /* 一：测块大小 */
    cache_flush();
    cache_load(0);

    while (b < 7 && cache_load(1u << b))
        b++;

    /* 二：测写缺失是否会把块装入缓存 */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    /* 三：测每组能容纳多少个块 */
    for (n = 2; n <= 17; n++) {
        cache_flush();

        /* 这些不同块一定落在同一组 */
        for (i = 0; i < n; i++)
            cache_load((uint32_t)i << 16);

        /* 如果全都还在，就还没有超过这组容量 */
        all_hit = 1;

        for (i = 0; i < n; i++) {
            if (!cache_load((uint32_t)i << 16)) {
                all_hit = 0;
                break;
            }
        }

        if (!all_hit) {
            E = n - 1;
            break;
        }
    }

    /* 四：逐渐增大地址间隔，测组索引位数 */
    for (s = 0; s <= 9; s++) {
        stride = 1u << (b + s);
        cache_flush();

        /* 尝试放入 E+1 个不同块 */
        for (i = 0; i <= E; i++)
            cache_load((uint32_t)i * stride);

        all_hit = 1;

        for (i = 0; i <= E; i++) {
            if (!cache_load((uint32_t)i * stride)) {
                all_hit = 0;
                break;
            }
        }

        if (!all_hit)
            break;
    }

        /* 五：识别替换策略 */
    int policy = POLICY_LRU;

    /* E=1 时三种策略没有区别，题目不评分 */
    if (E > 1) {
        int saw_hit = 0;
        int saw_miss = 0;
        int trial;

        /* 地址相隔这个距离，就会落在同一组 */
        stride = 1u << (b + s);

        for (trial = 0; trial < 1024; trial++) {
            cache_flush();

            /* 按顺序填满一组 */
            for (i = 0; i < E; i++)
                cache_load((uint32_t)i * stride);

            /* 让块 0 成为最近访问过的块 */
            cache_load(0);

            /* 装入一个新块，引发替换 */
            cache_load((uint32_t)E * stride);

            /* 检查块 0 是否还在 */
            if (cache_load(0))
                saw_hit = 1;
            else
                saw_miss = 1;

            /* 相同实验产生不同结果，说明是随机策略 */
            if (saw_hit && saw_miss) {
                policy = POLICY_RANDOM;
                break;
            }
        }

        if (policy != POLICY_RANDOM) {
            if (saw_miss)
                policy = POLICY_FIFO;
            else
                policy = POLICY_LRU;
        }
    }

    /* 每个缓存只报告一次 */
    report(b, s, E, policy, write_allocate);
}