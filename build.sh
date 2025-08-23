#!/bin/sh

CC='gcc'
CFLAGS='-Wall -Werror -Wextra'

SRCS='add.c'
OBJS='*.o'
DYN_DIR='.'
DYNAMIC_LIB='dyn'

MAIN='main.c'
EXEC_NAME='dynamic'

create_dynamic_library() {
    $CC $CFLAGS -c -fPIC $SRCS
    $CC $CFLAGS -shared $OBJS -o lib$DYNAMIC_LIB.so
}

link_executable() {
    $CC $CFLAGS $MAIN -ldl -L$DYN_DIR -l$DYNAMIC_LIB -o $EXEC_NAME
}

set -xe

create_dynamic_library
link_executable