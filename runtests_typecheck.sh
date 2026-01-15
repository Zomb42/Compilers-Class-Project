#!/bin/bash

echo "Running B-Minor Typecheck Tests"
echo "================================"

passed=0
failed=0

# Create test directories if they don't exist
mkdir -p test/typecheck

# Test good cases (should succeed with no errors)
echo "Testing valid B-Minor code..."
for testfile in test/typecheck/good*.bminor
do
    if [ -f "$testfile" ]; then
        ./bminor --typecheck "$testfile" > "$testfile.out" 2>&1
        
        if [ $? -eq 0 ] ; then
            echo "✓ $testfile success (as expected)"
            ((passed++))
        else
            echo "✗ $testfile failure (INCORRECT - should have passed)"
            echo "  Output:"
            cat "$testfile.out" | head -10 | sed 's/^/    /'
            ((failed++))
        fi
    fi
done

# Test bad cases (should fail with errors)
echo ""
echo "Testing invalid B-Minor code..."
for testfile in test/typecheck/bad*.bminor
do
    if [ -f "$testfile" ]; then
        ./bminor --typecheck "$testfile" > "$testfile.out" 2>&1
        
        if  [ $? -ne 0 ]; then
            echo "✓ $testfile failure (as expected)"
            ((passed++))
        else
            echo "✗ $testfile success (INCORRECT - should have failed)"
            echo "  Output:"
            cat "$testfile.out" | head -10 | sed 's/^/    /'
            ((failed++))
        fi
    fi
done

echo ""
echo "================================"
echo "Typecheck Tests Summary:"
echo "  Passed: $passed"
echo "  Failed: $failed"
echo "================================"

if [ $failed -eq 0 ]; then
    echo "All typecheck tests passed!"
    exit 0
else
    echo "Some typecheck tests failed!"
    exit 1
fi