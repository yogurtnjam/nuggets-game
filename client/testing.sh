#!/bin/bash
# testing.sh - client test cases for Nuggets

# These tests focus on argument validation and address parsing.
# They should all exit quickly without needing a running server.

echo "=== Client Tests (5 total) ==="
echo ""

echo "Test 1: No arguments (usage)"
./client
echo ""

echo "Test 2: Missing port argument (usage)"
./client localhost
echo ""

echo "Test 3: Too many arguments (usage)"
./client localhost 1234 playername extra
echo ""

echo "Test 4: Invalid hostname (address resolution fails)"
./client no-such-host.invalid 1234
echo ""

echo "Test 5: Invalid port (address resolution fails)"
./client localhost notaport
echo ""

echo "=== Tests complete ==="
