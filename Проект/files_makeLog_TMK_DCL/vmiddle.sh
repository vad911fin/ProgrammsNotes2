#!/bin/bash
(valgrind --tool=memcheck --leak-check=yes bin/tmk-middle 2>&1) | tee middle.log
