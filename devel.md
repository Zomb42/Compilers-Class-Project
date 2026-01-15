# Derick Shi's Development Logs

Personal reflections that were written as the project was being built
--- 

### Encoder

This part of the compiler decodes a string in bminor into a normal string in C. The checks for double quotes and decodes any backslash and escape characters into their encoded meaning for the C string. I have not programmed much in C for almost a year until now, so I think the most challenging part tof this assignment was remembering the details of C and also understanding what this assignment was asking for. I needed to take some time to review how C was compiled again and also how strings work in C like with the char pointers to edit a string. I think it was useful to use gemini to relearn all of these C concepts quickly for this assignment and it was helpful for bugchecking as well. Besides reviewing C, I think the hardest specific part was understanding the hex part and what it really meant, but I think I figured it out. It was easier to code the main structure of the assignment, as I don't think there is too much that needs to be done. 


### Scanner

This part of the assignment involved using Flex to generate a lexical analyzer that tokenizes B-Minor-source code into meaningful symbols like keywords, operators, and many others. Like the previous part of this assignment, I think the most challenging aspect was understanding what I was supposed to do initially for this assignment, like I was really confused in that I had to use flex to describe regex patterns to make the scanner. There was also some effort needed to cover all of the test cases. I had checked some test cases with a friend as well to make sure that I had proper coverage. In order to understand learn Flex, I used some gemini which really cleared up some confusion.

### Parser

This part of the assignment used bison to create a parser for B-minor and detect whether or not the tokens from the scanner could be constructed from a Bminor grammer in order to validate the compiled code. I think this assignment was fairly difficult in understanding how bison works and also eliminating shift/reduce and reduce/reduce conflicts. There was a lot of extra recursion and decomposition of nonterminals due to the specificities of the bminor language. I had an issue where the tokens defined in the token.h was conflicting with the parser.tab.h, so I ignored it and redefined the tokens. I think claude was pretty helpful in helping me understand the bison parsing process and for debugging. 


# Printer

This part of the assignment was to create the AST for our compiler and prints out the code. This assignment was fairly difficult in the amount of additional work that needed to be done. I might not have been that efficient, but there was a lot of extra code that needed to be added for the specific printing logic in the expr.c, decl.c, and stmt.c which lead to silly mistakes and time spent debugging. I also had to adjust parser to accept print; as well as reject empty arrays in a declaration. The workaround token.h issue which was described above also proved to be annoying in this situation as I think there was an issue with the lookahead in that identifieres were misclassified with : instead of the actual variable name. This was due to the yytext not being saved. I found a workaround by saving the value directly as the name. I utilized claude for a lot of the setup and debugging needed. 

# Resolver

This part of the assignment was to read throught the AST and bound refernces to a variable to their declaration. Before moving on this part of the assignment, I had to resolve some previous formatting and order flaws for the printer. I was originally a bit confused with this assignment and how the structure utilized the stack of hash tables, but I think re-reading the textbook and asking claude was pretty help in my understanding. It was a bit of work to implement all of the scope API calls, but I think the logic was much more clear on what to do than once you understand the connections compared to the other previous tasks. I also appreciated having the hashtable implemented for us already, as I don't quite remember its implementation within C. 

# Typechecker 

This part of the assignment was to traverse the abstract syntax tree recursively and check the type of each expression and ensure it matches with what is expected. I think this assignment was definitely much more challenging in amount of details that was required. I think the main concept was straightforward but it's just that there are lot of different typing errors that needed to be caught. The implementation of the auto keyword was especially challenging and made me develop a 2 pass type checking approach for my typechecker. There was also a lot of back and forth and I also went back and had to change my scanner a bit. I also spent a lot of time debugging the issue where my resolver needed to reuse symbols for function declarations instead of creating new ones. I also had some issues with the function prototype as I was creating a new symbol for every declaration instead of reusing the same one. I think claude was definitely really helpful in generating the test cases to ensure the typechecker works. 

# Codegen

This part of the assignment was to traverse the AST and generate the x86 assembly code required to actually compile and run the code. I think this was the most challenging assignment to date due to the openiness of the task at hand. It really challenged me to remember a lot of the concepts found within computer architecture of how to manage the stack to model the movement of data within the code. There was also a need to familiarize myself with how the x86 assembly language really functioned. One particular interesting challlenge that I faced was how to enable the # operation on an array passed into a local function. I'm not sure if this is ideal, but I found a workaround by appending the size with the array data and offsetting the access to the elements. Claude was definitely helpful in helping me figure out edge cases for this assignment. For the array bounds checking, I followed the instructions as it mentioned how out of bounds error should be detected during runtime and not compile, so if there is out of bounds error, it may compile but in an interesting way. 

