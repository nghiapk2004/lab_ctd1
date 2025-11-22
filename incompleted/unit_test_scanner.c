/* to build test file (Windows with MinGW/GCC):
   - go to folder incompleted
   - Make sure cmocka is installed (you can use vcpkg or build from source)
   - For vcpkg: vcpkg install cmocka
   - run the following command (adjust paths if needed):
     gcc -I. -I"C:/cmocka/install/include" -L"C:/cmocka/install/lib" -DUNIT_TEST -o unit_test_scanner.exe unit_test_scanner.c reader.c charcode.c token.c error.c -lcmocka
   - Then run: .\unit_test_scanner.exe
*/

#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
// 
#include "reader.h"
#include "charcode.h"
#include "token.h"
#include "error.h"
#include "scanner.c"


extern int lineNo;
extern int colNo;
extern int currentChar;

extern CharCode charCodes[];

/* A test case that does nothing and succeeds. */
static void null_test_success(void **state) {
    (void) state; /* unused */
}

/* A test case that tests EOF handling in skipBlank */
static void test_EOF(void **state) {
    (void) state; /* unused */
    currentChar = EOF;
    skipBlank();
    assert_int_equal(currentChar, EOF);
}

/*
 * Helper function to compare contents of two files
 */
static void compare_file_contents(const char *file1, const char *file2) {
    FILE *f1 = fopen(file1, "r");
    FILE *f2 = fopen(file2, "r");
    assert_non_null(f1);
    assert_non_null(f2);

    char line1[1024];
    char line2[1024];
    int line_num = 0;
    
    char *result1, *result2;
    
    while (1) {
        line_num++;
        result1 = fgets(line1, sizeof(line1), f1);
        result2 = fgets(line2, sizeof(line2), f2);
        
        // Both files ended at the same time - OK
        if (result1 == NULL && result2 == NULL) {
            break;
        }
        
        // One file ended before the other - FAIL
        if (result1 == NULL || result2 == NULL) {
            if (result1 == NULL) {
                printf("File %s ended early at line %d\n", file1, line_num);
            } else {
                printf("File %s ended early at line %d\n", file2, line_num);
            }
            fclose(f1);
            fclose(f2);
            fail_msg("Files have different number of lines");
            return;
        }
        
        // Compare the lines
        if (strcmp(line1, line2) != 0) {
            printf("Difference at line %d:\n", line_num);
            printf("  Expected: %s", line2);
            printf("  Got:      %s", line1);
        }
        assert_string_equal(line1, line2);
    }

    fclose(f1);
    fclose(f2);
}

/* Helper to run scan and save to temp file - NO ASSERTIONS */
static int run_scan_to_file(char *input_filename, char *output_filename) {
    FILE *temp_file;
    int saved_stdout;
    int status;
    
    // Save original stdout file descriptor
    fflush(stdout);
    saved_stdout = dup(fileno(stdout));
    if (saved_stdout < 0) return IO_ERROR;
    
    // Open temp file
    temp_file = fopen(output_filename, "w");
    if (!temp_file) {
        close(saved_stdout);
        return IO_ERROR;
    }
    
    // Redirect stdout to temp file
    int temp_fd = fileno(temp_file);
    dup2(temp_fd, fileno(stdout));
    fclose(temp_file);  // Close FILE*, but fd is still open via stdout
    
    // Run scan
    status = scan(input_filename);
    
    // ALWAYS restore stdout (even if scan fails)
    fflush(stdout);
    dup2(saved_stdout, fileno(stdout));
    close(saved_stdout);
    
    // Clear any errors on stdout
    clearerr(stdout);
    
    return status;
}

/* Helper function to test scanning of input files */
static void test_scan(char *input_filename, char *expected_output_filename) {
    char temp_filename[] = "temp.txt";
    int status;
    
    // Run scan with stdout redirected (no assertions inside)
    status = run_scan_to_file(input_filename, temp_filename);
    
    // Now do assertions with stdout properly restored
    assert_int_equal(status, IO_SUCCESS);
    compare_file_contents(temp_filename, expected_output_filename);
    
    remove(temp_filename);
}

/* Test case for example1.kpl */
static void test_input1(void **state) {
    (void) state; /* unused */
    test_scan("../test/example1.kpl", "../test/result1.txt");
    assert_true(currentChar == EOF);
}

/* Test case for example2.kpl */
static void test_input2(void **state) {
    (void) state; /* unused */
    test_scan("../test/example2.kpl", "../test/result2.txt");
    assert_true(currentChar == EOF);
}

/* Test case for example3.kpl */
static void test_input3(void **state) {
    (void) state; /* unused */
    test_scan("../test/example3.kpl", "../test/result3.txt");
    assert_true(1);
}

/* Test case for example4.kpl */
static void test_input4(void **state) {
    (void) state; /* unused */
    test_scan("../test/example4.kpl", "../test/result4.txt");
    assert_true(1);
}

/* Test case for example5.kpl */
static void test_input5(void **state) {
    (void) state; /* unused */
    test_scan("../test/example5.kpl", "../test/result5.txt");
    assert_true(1);
}

/* Test case for example6.kpl */
static void test_input6(void **state) {
    (void) state; /* unused */
    test_scan("../test/example6.kpl", "../test/result6.txt");
    assert_true(1);
}

/* Test case for example7.kpl */
static void test_input7(void **state) {
    (void) state; /* unused */
    test_scan("../test/example7.kpl", "../test/result7.txt");
    assert_true(1);
}


int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_input1),
        cmocka_unit_test(test_input2),
        cmocka_unit_test(test_input3),
        cmocka_unit_test(test_input4),
        cmocka_unit_test(test_input5),
        cmocka_unit_test(test_input6),
        cmocka_unit_test(test_input7),
        cmocka_unit_test(null_test_success),
        cmocka_unit_test(test_EOF),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}