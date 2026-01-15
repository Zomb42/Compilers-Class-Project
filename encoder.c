#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "encoder.h"

// To convert single hex character to integer
int hex_to_int(char c) {

    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }

    return -1; 
}

// to decode an encoded B-Minor string
int string_decode(const char *es, char *s) {
    if (!es || !s) {
        return 0;
    }
    
    int len = strlen(es);
    if (len < 2) {
        return 0;
    } 
    
    // Check for opening and closing quotes
    if (es[0] != '"' || es[len-1] != '"') {
        fprintf(stderr, "Error: Encoded string must be enclosed in double quotes.\n");
        return 0;
    }
    
    int i = 1; //initial string
    int j = 0; //output string indexpointer        


    while (i < len - 1) { // stop before closing quote so instead of len
        if (j >= 255) {
            fprintf(stderr, "Error: Decoded string exceeds 255 characters.\n");
            return 0;
        }
        if (es[i] == '\\') { 
            
            /*
            if (i + 1 >= len - 1) {
                fprintf(stderr, "Error: Unterminated escape sequence at the end of the string.\n");
                return 0;
            } */
            
            i++; 
            switch (es[i]) {
                case 'a':  s[j] = '\a'; j++; break; // Bell
                case 'b':  s[j] = '\b'; j++; break; // Backspace
                case 'e':  s[j] = '\x1B'; j++; break; // Escape
                case 'f':  s[j] = '\f'; j++; break; // Form feed
                case 'n':  s[j] = '\n'; j++; break; // Newline
                case 'r':  s[j] = '\r'; j++; break; // Carriage Return
                case 't':  s[j] = '\t'; j++; break; // Tab
                case 'v':  s[j] = '\v'; j++; break; // Vertical tab
                case '\\': s[j] = '\\'; j++; break; // Backslash
                case '\'': s[j] = '\''; j++; break; // Single quote
                case '"':  s[j] = '"'; j++; break;  // Double quote
                case '0':
                    // Check for \0xHH sequence
                    if (i + 3 < len - 1 && es[i+1] == 'x') {
                        int h1 = hex_to_int(es[i+2]);
                        int h2 = hex_to_int(es[i+3]);
                        if (h1 >= 0 && h2 >= 0) {
                            s[j] = (char)(h1 * 16 + h2);
                            j++;
                            i += 3; // Skip 'x' and the two hex digits
                            break; // Break out of the switch
                        }
                    }
                    // If not a valid \0xHH sequence, treat '0' literally.
                    s[j] = '0';
                    j++;
                    break;
                default:
                    // Any other character after backslash represents itself
                    s[j] = es[i];
                    j++;
                    break;
            }
        } else if (es[i] >= 32 && es[i] <= 127) {
            // Regular ASCII character
            s[j] = es[i];
            j++;
        } else {
            // Invalid character (outside ASCII 32-127 range)
            fprintf(stderr, "Error: Invalid character '%c' in encoded string. Must be within ASCII range 32-127.\n", es[i]);
            return 0;
        }
        i++;
    }
    
    s[j] = '\0'; // Null terminate
    return 1; // Success
}

// Function to encode a regular string into B-Minor format. Structure is similar but kind of the opposite
void string_encode(const char *s, char *es) {
    if (!s || !es) return;
    
    int i = 0, j = 0;
    es[j] = '"'; 
    j++;
    
    while (s[i]) {
        switch (s[i]) {
            case '\a':  es[j] = '\\'; j++; es[j] = 'a'; j++; break;
            case '\b':  es[j] = '\\'; j++; es[j] = 'b'; j++; break;
            case '\x1B': es[j] = '\\'; j++; es[j] = 'e'; j++; break; //Adding a literal \n or \e for instance
            case '\f':  es[j] = '\\'; j++; es[j] = 'f'; j++; break;
            case '\n':  es[j] = '\\'; j++; es[j] = 'n'; j++; break;
            case '\r':  es[j] = '\\'; j++; es[j] = 'r'; j++; break;
            case '\t':  es[j] = '\\'; j++; es[j] = 't'; j++; break;
            case '\v':  es[j] = '\\'; j++; es[j] = 'v'; j++; break;
            case '\\':  es[j] = '\\'; j++; es[j] = '\\'; j++; break;
            case '\'':  es[j] = '\\'; j++; es[j] = '\''; j++; break;
            case '"':   es[j] = '\\'; j++; es[j] = '"'; j++; break;
            default:
                if (s[i] >= 32 && s[i] <= 127) {
                    es[j] = s[i];
                    j++;
                } else {
                    // Use hex escape for non-printable chars
                    sprintf(&es[j], "\\0x%02X", (unsigned char)s[i]);
                    j += 5;
                }
                break;
        }
        i++;
    }
    
    es[j] = '"';
    j++;
    es[j] = '\0';  // Null terminate
}
