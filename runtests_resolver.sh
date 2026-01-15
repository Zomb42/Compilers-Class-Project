#!/bin/bash

echo "Running B-Minor Resolver Tests"
echo "=============================="

passed=0
failed=0

# Create test directories if they don't exist
mkdir -p test/resolve

# Test good cases (should succeed with exit code 0)
echo "Testing valid B-Minor code..."
for testfile in test/resolve/good*.bminor
do
    if [ -f "$testfile" ]; then
        ./bminor --resolve "$testfile" > "$testfile.out" 2>&1
        exit_code=$?
        
        # Should succeed (exit code 0)
        if [ $exit_code -eq 0 ]; then
            echo "✓ $testfile success (as expected)"
            ((passed++))
        else
            echo "✗ $testfile failure (INCORRECT - should have passed)"
            echo "  Exit code: $exit_code"
            echo "  Output:"
            cat "$testfile.out" | head -10 | sed 's/^/    /'
            ((failed++))
        fi
    fi
done

# Test bad cases (should fail with exit code 1)
echo ""
echo "Testing invalid B-Minor code..."
for testfile in test/resolve/bad*.bminor
do
    if [ -f "$testfile" ]; then
        ./bminor --resolve "$testfile" > "$testfile.out" 2>&1
        exit_code=$?
        
        # Should fail (exit code 1)
        if [ $exit_code -eq 1 ]; then
            echo "✓ $testfile failure (as expected)"
            ((passed++))
        else
            echo "✗ $testfile success (INCORRECT - should have failed)"
            echo "  Exit code: $exit_code"
            echo "  Output:"
            cat "$testfile.out" | head -10 | sed 's/^/    /'
            ((failed++))
        fi
    fi
done

echo ""
echo "=============================="
echo "Resolver Tests Summary:"
echo "  Passed: $passed"
echo "  Failed: $failed"
echo "=============================="

if [ $failed -eq 0 ]; then
    echo "All resolver tests passed!"
    exit 0
else
    echo "Some resolver tests failed!"
    exit 1
fi