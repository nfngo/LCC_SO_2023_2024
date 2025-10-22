#!/bin/bash
option="$1"
case ${option} in
    "test_1")
        # Test 1 - 7 requests at t = 0
        cd bin
        ./client execute 2000 -u "../../progs-TP23_24/progs-TP23_24/./void 2"
        ./client execute 50 -u "ps -l"
        ./client execute 100 -p "ls /etc | wc -l"
        ./client execute 12000 -p "../../progs-TP23_24/progs-TP23_24/./hello 5 | wc -l"
        ./client execute 500 -p "grep -v ^# /etc/passwd | cut -f7 -d: | uniq | wc -l"
        ./client execute 50 -u "ls /etc"
        ./client execute 100 -p "ps | wc -l"
    ;;
    "test_2")
        # Test 2 - 7 requests at different t
        cd bin
        # t = 0
        ./client execute 4000 -u "../../progs-TP23_24/progs-TP23_24/./void 4"
        # t = 1
        sleep 1
        ./client execute 50 -u "ps -l"
        # t = 3
        sleep 2
        ./client execute 100 -p "ls /etc | wc -l"
        ./client execute 12000 -p "../../progs-TP23_24/progs-TP23_24/./hello 5 | wc -l"
        ./client execute 500 -p "grep -v ^# /etc/passwd | cut -f7 -d: | uniq | wc -l"
        # t = 6
        sleep 3
        ./client execute 50 -u "ls /etc"
        ./client execute 100 -p "ps | wc -l"
    ;;
    "test_3")
        # Test 1
        cd bin
        ./client execute 100 -u "ls /etc"
        ./client execute 2000 -u "../../progs-TP23_24/progs-TP23_24/./void 2"
        ./client execute 100 -u "ps -l"
        ./client execute 50 -u "ps"
    ;;
    "status")
        # Check current status
        cd bin
        ./client status
    ;;
    "orchestrator_SJF")
        # Start orchestrator SJF
        cd bin
        ./orchestrator results 4 SJF
    ;;
    "orchestrator_FCFS")
        # Start orchestrator FCFS
        cd bin
        ./orchestrator results 4 FCFS
    ;;
    "exit")
        # Close server
        cd bin
        ./client exit
    ;;
    "clean")
        rm tmp/*
        rm -rf results
    ;;
esac