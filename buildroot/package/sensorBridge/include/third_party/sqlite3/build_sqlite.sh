#!/bin/bash

##CROSS_COMPILE=/usr/local/gcc-linaro-4.9-2016.02-x86_64_arm-linux-gnueabihf/bin/arm-linux-gnueabihf-gcc

/usr/local/gcc-linaro-4.9-2016.02-x86_64_arm-linux-gnueabihf/bin/arm-linux-gnueabihf-gcc -shared -fPIC -w -o libsqlite3.so sqlite3.c
/usr/local/gcc-linaro-4.9-2016.02-x86_64_arm-linux-gnueabihf/bin/arm-linux-gnueabihf-strip libsqlite3.so
##$(CROSS_COMPILE) sqlite3.so