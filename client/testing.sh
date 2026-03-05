#!/bin/bash

# testing.sh - 10 command-line test cases for client.c

echo "Test 1: Run with no arguments (expected: usage error)"
./client

echo "\nTest 2: Run with 1 argument (expected: usage error)"
./client localhost

echo "\nTest 3: Run with 4 arguments - too many (expected: usage error)"
./client localhost 12345 PlayerName ExtraArg

echo "\nTest 4: Run with invalid port format (expected: port/address error from message module)"
./client localhost abcde Player1

echo "\nTest 5: Run with unknown hostname (expected: address error)"
./client nonexistent.machine.local 12345 Player2

echo "\nTest 6: Spectator join (expected: connect to server, wait or fail if server is down)"
# Using actual values: local machine, random unused port
./client localhost 34567

echo "\nTest 7: Player join with normal name"
./client localhost 34567 "Alice"

echo "\nTest 8: Player join with spaces in name (single quoted argument)"
./client localhost 34567 "Bob The Builder"

echo "\nTest 9: Player join with extremely long name (checks snprintf truncation safely)"
./client localhost 34567 "ThisIsAVeryLongNameThatMightExceedTheNormalBoundsOfAPlayerNameExpectedByTheServer"

echo "\nTest 10: Player join with empty string as name"
./client localhost 34567 ""
