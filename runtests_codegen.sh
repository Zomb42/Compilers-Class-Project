#!/bin/bash

echo "Running B-Minor Code Generation Tests"
echo "=================================="

passed=0
failed=0

# Create test directories if they don't exist
mkdir -p test/codegen

echo "Testing code generation..."

for testfile in test/codegen/good*.bminor
do
    if [ -f "$testfile" ]; then
        basename=$(basename "$testfile" .bminor)
        
        # Compile to assembly
        ./bminor --codegen "$testfile" "test/codegen/${basename}.s" > "test/codegen/${basename}.out" 2>&1
        
        if [ $? -eq 0 ]; then
            # Try to assemble and link. I have the linking done here for the library.c file. Can obviously be manually linekd 
            gcc -g "test/codegen/${basename}.s" library.c -o "test/codegen/${basename}" 2> "test/codegen/${basename}.err"
            
            if [ $? -eq 0 ]; then
                # Run the program
                ./test/codegen/${basename} > /dev/null 2>&1
                exit_code=$?
                
                echo "✓ $testfile success (exit code: $exit_code)"
                ((passed++))
            else
                echo "✗ $testfile assembly failed"
                echo "  Assembly errors:"
                head -5 "test/codegen/${basename}.err" | sed 's/^/    /'
                ((failed++))
            fi
        else
            echo "✗ $testfile compilation failed"
            echo "  Errors:"
            head -5 "test/codegen/${basename}.out" | sed 's/^/    /'
            ((failed++))
        fi
    fi
done

echo ""
echo "=================================="
echo "Code Generation Tests Summary:"
echo "  Passed: $passed"
echo "  Failed: $failed"
echo "=================================="

if [ $failed -eq 0 ]; then
    echo "All code generation tests passed!"
    exit 0
else
    echo "Some code generation tests failed!"
    exit 1
fi