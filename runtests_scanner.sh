#!/bin/bash

echo "Running B-Minor Scanner Tests"
echo "============================="

passed=0
failed=0

# Create test directories if they don't exist
mkdir -p test/scanner

# Test good cases (should succeed)
echo "Testing valid B-Minor code..."
for testfile in test/scanner/good*.bminor
do
    if [ -f "$testfile" ]; then
        if ./bminor --scan "$testfile" > "$testfile.out" 2>&1
        then
            echo "✓ $testfile success (as expected)"
            ((passed++))
        else
            echo "✗ $testfile failure (INCORRECT - should have passed)"
            echo "  Output:"
            cat "$testfile.out" | head -5
            ((failed++))
        fi
    fi
done

# Test bad cases (should fail)
echo ""
echo "Testing invalid B-Minor code..."
for testfile in test/scanner/bad*.bminor
do
    if [ -f "$testfile" ]; then
        if ./bminor --scan "$testfile" > "$testfile.out" 2>&1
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
echo "============================="
echo "Tests passed: $passed"
echo "Tests failed: $failed"

if [ $failed -eq 0 ]; then
    echo "All scanner tests passed!"
    exit 0
else
    echo "Some scanner tests failed!"
    exit 1
fi