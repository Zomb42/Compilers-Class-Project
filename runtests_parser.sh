#!/bin/bash

passed=0
failed=0

# Test good cases
echo "Testing good parser cases..."
for testfile in test/parser/good*.bminor
do
    if [ -f "$testfile" ]; then
        ./bminor --parse $testfile > "$testfile.out" 2>&1
        if [ $? -eq 0 ] && grep -q "parse successful" "$testfile.out"; then
            echo "✓ $testfile passed (as expected)"
            ((passed++))
        else
            echo "✗ $testfile failed (should have passed)"
            ((failed++))
        fi
    fi
done

# Test bad cases
echo ""
echo "Testing bad parser cases..."
for testfile in test/parser/bad*.bminor
do
    if [ -f "$testfile" ]; then
        ./bminor --parse $testfile > "$testfile.out" 2>&1
        if [ $? -eq 1 ] && grep -q "parse error" "$testfile.out"; then
            echo "✓ $testfile passed (correctly rejected)"
            ((passed++))
        else
            echo "✗ $testfile failed (should have been rejected)"
            ((failed++))
        fi
    fi
done

echo ""
echo "Parser tests: $passed passed, $failed failed"