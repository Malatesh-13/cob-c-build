#include "shared.h"

int main(int argc, char **argv)
{
    COB_GO_REBUILD(argc, argv);

    Cob *f = cob_new(argc, argv);
    CobFlags *fl = cob_default_flags(f);
    cob_flags_add_include(fl, "cob_engine_benchmark/include");
    cob_flags_add_cflag(fl, "-O2");

    /* 1. Example App Target */
    COB_GLOB_LINK(f, "example_project/src/*.c", fl, BUILD_FOLDER "app");

    /* 2. Benchmark Suite - Core & Data Structures */
    CobObjs core_objs = {0};
    cob_compile_glob(f, "cob_engine_benchmark/src/core/*.c", fl, &core_objs);

    CobObjs ds_objs = {0};
    cob_compile_glob(f, "cob_engine_benchmark/src/ds/*.c", fl, &ds_objs);

    /* 3. Benchmark Suite - Cryptography */
    CobObjs crypto_objs = {0};
    cob_compile_glob(f, "cob_engine_benchmark/src/crypto/*.c", fl, &crypto_objs);

    /* 4. Benchmark Suite - Compiler & AST Engine */
    CobObjs compiler_objs = {0};
    cob_compile_glob(f, "cob_engine_benchmark/src/compiler/*.c", fl, &compiler_objs);

    /* 5. Benchmark Suite - Virtual Machine */
    CobObjs vm_objs = {0};
    cob_compile_glob(f, "cob_engine_benchmark/src/vm/*.c", fl, &vm_objs);

    /* 6. Applications */
    int comp_cli_main = cob_compile(f, "cob_engine_benchmark/src/apps/compiler_main.c", NULL, fl);
    int vm_runner_main = cob_compile(f, "cob_engine_benchmark/src/apps/vm_main.c", NULL, fl);
    int bench_main     = cob_compile(f, "cob_engine_benchmark/src/apps/benchmark_main.c", NULL, fl);
    int test_main      = cob_compile(f, "cob_engine_benchmark/src/apps/test_suite.c", NULL, fl);

    /* Helper array combiner for linking */
    const char *all_engine_objs[64];
    size_t engine_count = 0;
    for (size_t i = 0; i < core_objs.count; ++i) all_engine_objs[engine_count++] = core_objs.paths[i];
    for (size_t i = 0; i < ds_objs.count; ++i)   all_engine_objs[engine_count++] = ds_objs.paths[i];
    for (size_t i = 0; i < compiler_objs.count; ++i) all_engine_objs[engine_count++] = compiler_objs.paths[i];

    /* Link Target 1: Compiler CLI */
    const char *comp_cli_links[64];
    size_t comp_cli_count = 0;
    comp_cli_links[comp_cli_count++] = f->tasks[comp_cli_main].output;
    for (size_t i = 0; i < engine_count; ++i) comp_cli_links[comp_cli_count++] = all_engine_objs[i];
    CobObjs comp_cli_target = { comp_cli_links, comp_cli_count };
    cob_link(f, BUILD_FOLDER "compiler_cli", comp_cli_target, fl);

    /* Link Target 2: VM Runner */
    const char *vm_links[64];
    size_t vm_count = 0;
    vm_links[vm_count++] = f->tasks[vm_runner_main].output;
    for (size_t i = 0; i < engine_count; ++i) vm_links[vm_count++] = all_engine_objs[i];
    for (size_t i = 0; i < vm_objs.count; ++i) vm_links[vm_count++] = vm_objs.paths[i];
    CobObjs vm_target = { vm_links, vm_count };
    cob_link(f, BUILD_FOLDER "vm_runner", vm_target, fl);

    /* Link Target 3: Benchmark Runner */
    const char *bench_links[64];
    size_t bench_count = 0;
    bench_links[bench_count++] = f->tasks[bench_main].output;
    for (size_t i = 0; i < core_objs.count; ++i) bench_links[bench_count++] = core_objs.paths[i];
    for (size_t i = 0; i < ds_objs.count; ++i)   bench_links[bench_count++] = ds_objs.paths[i];
    for (size_t i = 0; i < crypto_objs.count; ++i) bench_links[bench_count++] = crypto_objs.paths[i];
    CobObjs bench_target = { bench_links, bench_count };
    cob_link(f, BUILD_FOLDER "benchmark_runner", bench_target, fl);

    /* Link Target 4: Test Suite */
    const char *test_links[64];
    size_t test_count = 0;
    test_links[test_count++] = f->tasks[test_main].output;
    for (size_t i = 0; i < engine_count; ++i) test_links[test_count++] = all_engine_objs[i];
    for (size_t i = 0; i < vm_objs.count; ++i) test_links[test_count++] = vm_objs.paths[i];
    for (size_t i = 0; i < crypto_objs.count; ++i) test_links[test_count++] = crypto_objs.paths[i];
    CobObjs test_target = { test_links, test_count };
    cob_link(f, BUILD_FOLDER "test_suite", test_target, fl);

    return cob_build(f);
}
