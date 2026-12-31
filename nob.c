#include "vendor/src/nob.h"
#define NOB_IMPLEMENTATION
#include "vendor/nob.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#define BUILD_DIR "build/"
#define SRC_DIR "src/"
#define INCLUDE_DIR "include/"
#define TESTS_DIR "tests/"


void usage(const char *program_name)
{
    fprintf(stderr, "USAGE: %s <COMMAND> [OPTIONS]\n\n", program_name);
    fprintf(stderr, "COMMANS:\n");
    fprintf(stderr, "    build [OPTIONS] - build library.\n");
    fprintf(stderr, "    test <name>     - run test from tests forder: tests/<name>.\n");
    fprintf(stderr, "    help            - print this help message.\n\n");
    fprintf(stderr, "OPTIONS:\n");
    fprintf(stderr, "  build:\n");
    fprintf(stderr, "    -shared  - build shared library (default is static).\n");
    fprintf(stderr, "    -release - set release mode (default is debug).\n\n");
}


typedef struct {
    bool shared;
    bool release;
} Build_Opt;


bool build_opts(Build_Opt *opt, const char *program_name, int argc, char **argv)
{
    *opt = (Build_Opt){0};
    while (argc != 0) {
        const char *arg = nob_shift(argv, argc);
        if (strcmp(arg, "-shared") == 0) {
            opt->shared = true;
        } else if (strcmp(arg, "-release") == 0) {
            opt->release = true;
        } else {
            usage(program_name);
            fprintf(stderr, "Unknown option: %s.\n", arg);
            return false;
        }
    }
    return true;
}


bool build(Build_Opt opt)
{
    Nob_Cmd cmd = {0};

    if (!nob_mkdir_if_not_exists(BUILD_DIR)) return false;

    nob_cmd_append(&cmd, "cc");
    if (opt.shared) {
        nob_cmd_append(&cmd, "-fPIC");
    }
    if (opt.release) {
        nob_cmd_append(&cmd, "-O3");
    } else {
        nob_cmd_append(&cmd, "-ggdb");
    }
    nob_cmd_append(&cmd, "-c", SRC_DIR"unity.c");
    nob_cmd_append(&cmd, "-o", BUILD_DIR"mystd.o");
    nob_cmd_append(&cmd, "-I"INCLUDE_DIR);

    if (!nob_cmd_run(&cmd)) return false;

    if (opt.shared) {
        nob_cmd_append(&cmd, "cc");
        nob_cmd_append(&cmd, "-shared");
        nob_cmd_append(&cmd, "-o", BUILD_DIR"libmystd.so");
        nob_cmd_append(&cmd, BUILD_DIR"mystd.o");
    } else {
        nob_cmd_append(&cmd, "ar");
        nob_cmd_append(&cmd, "rcs");
        nob_cmd_append(&cmd, BUILD_DIR"libmystd.a");
        nob_cmd_append(&cmd, BUILD_DIR"mystd.o");
    }

    if (!nob_cmd_run(&cmd)) return false;

    return true;
}


typedef struct {
    Build_Opt build;
    const char* test_name;
    const char* test_dir;
} Test_Opt;


bool test_opts(Test_Opt *opt, const char *program_name, int argc, char **argv)
{
    *opt = (Test_Opt){0};

    if (argc == 0) {
        usage(program_name);
        fprintf(stderr, "Expected test name. See tests/ folder.\n");
        return false;
    }

    opt->test_name = nob_shift(argv, argc);

    opt->test_dir = nob_temp_sprintf("%s/%s", TESTS_DIR, opt->test_name);

    if (!nob_file_exists(opt->test_dir)) {
        usage(program_name);
        fprintf(stderr, "Test %s doesn't exist. See tests/ folder.\n", opt->test_name);
        return false;
    }

    if (!build_opts(&opt->build, program_name, argc, argv)) return false;

    return true;
}


bool run_test(Test_Opt opt)
{
    if (!build(opt.build)) return false;

    Nob_Cmd cmd = {0};

    const char *output = nob_temp_sprintf("%s/main", opt.test_dir);
    nob_cmd_append(&cmd, "cc");
    nob_cmd_append(&cmd, "-o", output);
    nob_cmd_append(&cmd, nob_temp_sprintf("%s/main.c", opt.test_dir));
    nob_cmd_append(&cmd, "-I"INCLUDE_DIR);
    nob_cmd_append(&cmd, "-L"BUILD_DIR);
    if (opt.build.shared) {
        nob_cmd_append(&cmd, "-l:libmystd.so");
        nob_cmd_append(&cmd, "-Wl,-rpath,./");
    } else {
        nob_cmd_append(&cmd, "-l:libmystd.a");
    }
    if (opt.build.release) {
        nob_cmd_append(&cmd, "-O3");
    } else {
        nob_cmd_append(&cmd, "-ggdb");
    }

    if (!nob_cmd_run(&cmd)) return false;

    if (opt.build.shared) {
        const char *link = nob_temp_sprintf("%s/libmystd.so", opt.test_dir);
        if (nob_file_exists(link)) nob_delete_file(link);
        nob_cmd_append(&cmd, "ln", "-s");
        nob_cmd_append(&cmd, "../../"BUILD_DIR"libmystd.so");
        nob_cmd_append(&cmd, link);
        if (!nob_cmd_run(&cmd)) return false;
    }

    chdir(opt.test_dir);

    nob_cmd_append(&cmd, "./main");
    bool result = nob_cmd_run(&cmd);
    chdir("../..");
    return result;
}


int main(int argc, char **argv)
{
    NOB_GO_REBUILD_URSELF(argc, argv);

    const char *program_name = nob_shift(argv, argc);
    if (argc == 0) {
        usage(program_name);
        fprintf(stderr, "Expected command\n");
        return 1;
    }
    const char *command = nob_shift(argv, argc);

    if (strcmp(command, "build") == 0) {
        Build_Opt opt = {0};
        if (!build_opts(&opt, program_name, argc, argv)) return 1;
        if (!build(opt)) return 1;
    } else if (strcmp(command, "test") == 0) {
        Test_Opt opt = {0};
        if (!test_opts(&opt, program_name, argc, argv)) return 1;
        if (!run_test(opt)) return 1;
    } else if (strcmp(command, "help") == 0) {
        usage(program_name);
    }

    return 0;
}
