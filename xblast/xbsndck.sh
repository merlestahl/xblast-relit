#!/bin/sh
l=`find /proc -name stat -exec grep xblast {} \; 2>/dev/null`; 
if [ -n "$l" ];  
    then
    exit 1; 
else 
    exit 0;
fi