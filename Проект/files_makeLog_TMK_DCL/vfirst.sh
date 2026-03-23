#!/bin/bash
(valgrind --tool=memcheck --leak-check=yes bin/tmk-first localhost 9999 2>&1) | tee first.log
