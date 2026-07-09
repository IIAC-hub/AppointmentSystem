#!/usr/bin/bash

make clean

make

if [ -f "ser" ]
then 
    ulimit -n 1000000
    ./ser
else
    echo "没有可执行程序"
fi