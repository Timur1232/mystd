#!/usr/bin/env bash

set -eox pipefail

CC="${CC:-cc}"

$CC -o main main.c -ggdb -Wall -Wextra
./main
