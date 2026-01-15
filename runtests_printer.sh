#!/bin/bash

passed=0
failed=0

# Test good cases
echo "Testing good printer cases..."
for testfile in test/printer/good*.bminor
do
    if [ -f "$testfile" ]; then
        # try to pretty-print the file
        ./bminor --print "$testfile" > "$testfile.out" 2>&1
        
        if [ $? -eq 0 ]; then
            # check if the output can be parsed (is valid B-Minor)
            ./bminor --parse "$testfile.out" > /dev/null 2>&1
            
            if [ $? -eq 0 ]; then
                # Test idempotency - print again and compare
                ./bminor --print "$testfile.out" > "$testfile.out2" 2>&1
                
                if diff -q "$testfile.out" "$testfile.out2" > /dev/null 2>&1; then
                    echo "✓ $testfile passed (formatted and consistent)"
                    ((passed++))
                else
                    echo "✗ $testfile failed (not consistent)"
                    ((failed++))
                fi
                
                rm -f "$testfile.out2"
            else
                echo "✗ $testfile failed (output not parseable)"
                ((failed++))
            fi
        else
            echo "✗ $testfile failed (print error)"
            cat "$testfile.out"
            ((failed++))
        fi
    fi
done

echo ""
echo "Printer tests: $passed passed, $failed failed"