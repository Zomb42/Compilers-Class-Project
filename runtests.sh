#!/bin/bash

echo "Running B-Minor String Encoder Tests"
echo "===================================="

passed=0
failed=0

# Test good cases (should succeed)
echo "Testing valid strings..."
for testfile in test/encode/good*.bminor
do
    if [ -f "$testfile" ]; then
        if ./bminor --encode "$testfile" > "$testfile.out" 2>&1
        then
            echo "✓ $testfile success (as expected)"
            ((passed++))
        else
            echo "✗ $testfile failure (INCORRECT - should have passed)"
            ((failed++))
        fi
    fi
done

# Test bad cases (should fail)
echo ""
echo "Testing invalid strings..."
for testfile in test/encode/bad*.bminor
do
    if [ -f "$testfile" ]; then
        if ./bminor --encode "$testfile" > "$testfile.out" 2>&1
        then
            echo "✗ $testfile success (INCORRECT - should have failed)"
            ((failed++))
        else
            echo "✓ $testfile failure (as expected)"
            ((passed++))
        fi
    fi
done

echo ""
echo "===================================="
echo "Tests passed: $passed"
echo "Tests failed: $failed"

if [ $failed -eq 0 ]; then
    echo "All tests passed!"
    exit 0
else
    echo "Some tests failed!"
    exit 1
fi