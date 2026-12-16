#ifndef MONITOR_H
#define MONITOR_H

#include <stdio.h>

#define X_MIN          5.0
#define X_MAX          70.0
#define X_NORM_LO      25.0
#define X_NORM_HI      48.0
#define X_CENTER       36.5
#define Q0_DEFAULT     45.0
#define DQ_DEFAULT     11.0
#define DQ_ALARM       25.0
#define Q_MIN_SAFE     10.0
#define N_DEFAULT      70
#define N_LIMIT_MIN    1
#define N_LIMIT_MAX    10000
#define EPS            0.01
#define K_LOW          2.0
#define B_LOW          10.0
#define DIV_MID        7.0
#define B_MID          45.0
#define K_HIGH         3.0
#define B_HIGH         55.0
#define Q0_LIMIT_MIN   10.0
#define Q0_LIMIT_MAX   100.0
#define DQ_LIMIT_MIN   1.0
#define DQ_LIMIT_MAX   50.0
#define LINE_BUF_SIZE  128
#define PATH_BUF_SIZE  256
#define TEST_X1        30.0
#define TEST_Q1        51.04
#define TEST_X2        25.0
#define TEST_Q2        63.89
#define TEST_X3        20.0
#define TEST_Q3        0.00
#define TESTS_TOTAL    3
#define PARSE_EMPTY    0
#define PARSE_OK       1
#define PARSE_FORMAT  -1
#define PARSE_RANGE   -2
#define DEFAULT_INPUT  "input.txt"
#define OUTPUT_FILE    "output.txt"

typedef enum {
    STATE_NORMAL = 1,
    STATE_WARNING = 2,
    STATE_ALARM = 3
} ProcessState;

typedef enum {
    VIEW_ALL = 1,
    VIEW_DEVIATIONS = 2
} ViewMode;

typedef struct {
    int valid;
    int errors;
    int status;
} StreamResult;

double calculate_q(double x);

ProcessState check_control(double q, double q0, double dq_max);

int parse_and_validate_line(const char* line, double* x);

int run_self_tests(void);

StreamResult process_stream(const char* input_path, double q0, double dq_max,
    int max_measures, ViewMode view_mode);

#endif
