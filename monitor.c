#define _CRT_SECURE_NO_WARNINGS
#include "monitor.h"
#include <math.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#define ISATTY _isatty
#define FILENO _fileno
#else
#include <unistd.h>
#define ISATTY isatty
#define FILENO fileno
#endif

double calculate_q(double x) {
    if (x < X_NORM_LO) {
        return K_LOW * (x - X_NORM_LO) + B_LOW;
    }
    else if (x <= X_NORM_HI) {
        return pow(x - X_CENTER, 2.0) / DIV_MID + B_MID;
    }
    else {
        return K_HIGH * sqrt(x - X_NORM_HI + 1.0) + B_HIGH;
    }
}

ProcessState check_control(double q, double q0, double dq_max) {
    double diff = fabs(q - q0);

    if (diff <= dq_max) {
        return STATE_NORMAL;
    }
    else if (diff <= DQ_ALARM && q >= Q_MIN_SAFE) {
        return STATE_WARNING;
    }
    else {
        return STATE_ALARM;
    }
}

int parse_and_validate_line(const char* line, double* x) {
    char extra = '\0';
    int items = 0;

    if (line == NULL || x == NULL) {
        return PARSE_FORMAT;
    }

    items = sscanf(line, " %lf %c", x, &extra);
    if (items == EOF || items == 0) {
        if (strspn(line, " \t\r\n") == strlen(line)) {
            return PARSE_EMPTY;
        }
        return PARSE_FORMAT;
    }
    if (items > 1) {
        return PARSE_FORMAT;
    }
    if (*x < X_MIN || *x > X_MAX) {
        return PARSE_RANGE;
    }
    return PARSE_OK;
}

int run_self_tests(void) {
    int passed = 0;
    double q1 = calculate_q(TEST_X1);
    double q2 = calculate_q(TEST_X2);
    double q3 = calculate_q(TEST_X3);

    if (fabs(q1 - TEST_Q1) < EPS && check_control(q1, Q0_DEFAULT, DQ_DEFAULT) == STATE_NORMAL) {
        passed = passed + 1;
    }
    if (fabs(q2 - TEST_Q2) < EPS && check_control(q2, Q0_DEFAULT, DQ_DEFAULT) == STATE_WARNING) {
        passed = passed + 1;
    }
    if (fabs(q3 - TEST_Q3) < EPS && check_control(q3, Q0_DEFAULT, DQ_DEFAULT) == STATE_ALARM) {
        passed = passed + 1;
    }
    return (passed == TESTS_TOTAL) ? 1 : 0;
}

int process_stream(const char* input_path, double q0, double dq_max,
    int max_measures, int view_mode,
    int* out_valid, int* out_errors) {
    FILE* in_file = NULL;
    FILE* out_file = NULL;
    char line_buf[LINE_BUF_SIZE];
    int use_stdin = 0;
    int line_num = 0;
    int valid_count = 0;
    int error_count = 0;
    int non_empty_lines = 0;
    double x = 0.0;
    double q = 0.0;
    double diff = 0.0;
    int parse_res = 0;
    ProcessState state = STATE_NORMAL;

    if (input_path == NULL || out_valid == NULL || out_errors == NULL) {
        return -1;
    }

    if (strcmp(input_path, "-") == 0 || input_path[0] == '\0') {
        use_stdin = 1;
        in_file = stdin;
        if (ISATTY(FILENO(stdin))) {
            printf("Ввод из стандартного потока (stdin). Вводите значения X (Ctrl+Z / Ctrl+D для завершения):\n");
        }
    }
    else {
        in_file = fopen(input_path, "r");
        if (in_file == NULL) {
            perror("Ошибка открытия входного файла");
            return -1;
        }
    }

    out_file = fopen(OUTPUT_FILE, "w");
    if (out_file == NULL) {
        perror("Ошибка создания выходного файла");
        if (!use_stdin) {
            fclose(in_file);
        }
        return -1;
    }

    printf("\n[ПРОГРАММА: РАБОТА] Потоковая обработка '%s'...\n",
        use_stdin ? "stdin" : input_path);
    printf("Параметры: Q0 = %.2f | dQ_max = %.2f | Лимит N = %d\n", q0, dq_max, max_measures);
    printf("--------------------------------------------------------------------------\n");

    fprintf(out_file, "Протокол мониторинга | Источник: %s | Q0 = %.2f, dQ_max = %.2f, N = %d\n",
        use_stdin ? "stdin" : input_path, q0, dq_max, max_measures);
    fprintf(out_file, "--------------------------------------------------------------------------\n");

    while (valid_count < max_measures && fgets(line_buf, sizeof(line_buf), in_file) != NULL) {
        line_num = line_num + 1;
        parse_res = parse_and_validate_line(line_buf, &x);

        if (parse_res == PARSE_EMPTY) {
            continue;
        }
        non_empty_lines = non_empty_lines + 1;

        if (parse_res == PARSE_FORMAT) {
            error_count = error_count + 1;
            fprintf(stderr, "Строка %2d | ОШИБКА ФОРМАТА: некорректная запись в потоке\n", line_num);
            fprintf(out_file, "Строка %2d | ОШИБКА ФОРМАТА\n", line_num);
            continue;
        }

        if (parse_res == PARSE_RANGE) {
            error_count = error_count + 1;
            fprintf(stderr, "Строка %2d | X = %6.2f | ОШИБКА ОДЗ: вне диапазона [%.1f; %.1f]\n",
                line_num, x, X_MIN, X_MAX);
            fprintf(out_file, "Строка %2d | X = %6.2f | ОШИБКА ОДЗ\n", line_num, x);
            continue;
        }

        q = calculate_q(x);
        state = check_control(q, q0, dq_max);
        diff = fabs(q - q0);
        valid_count = valid_count + 1;

        if (state == STATE_NORMAL) {
            if (view_mode == 1) {
                printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: НОРМА (|Q-Q0|=%.2f <= %.2f)\n",
                    line_num, x, q, diff, dq_max);
            }
            fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: НОРМА (|Q-Q0|=%.2f <= %.2f)\n",
                line_num, x, q, diff, dq_max);
        }
        else if (state == STATE_WARNING) {
            printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: ПРЕДУПРЕЖДЕНИЕ (|Q-Q0|=%.2f > dQ=%.2f)\n",
                line_num, x, q, diff, dq_max);
            fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ПРЕДУПРЕЖДЕНИЕ (|Q-Q0|=%.2f > dQ=%.2f)\n",
                line_num, x, q, diff, dq_max);
        }
        else {
            if (q < Q_MIN_SAFE) {
                printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА! (Q=%.2f < Q_min=%.2f)\n",
                    line_num, x, q, q, Q_MIN_SAFE);
                fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА! (Q=%.2f < Q_min=%.2f)\n",
                    line_num, x, q, q, Q_MIN_SAFE);
            }
            else {
                printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА! (|Q-Q0|=%.2f > %.2f)\n",
                    line_num, x, q, diff, DQ_ALARM);
                fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА! (|Q-Q0|=%.2f > %.2f)\n",
                    line_num, x, q, diff, DQ_ALARM);
            }
        }
    }

    if (non_empty_lines == 0) {
        fprintf(stderr, "Предупреждение: входной поток '%s' пуст или не содержит данных!\n",
            use_stdin ? "stdin" : input_path);
        fprintf(out_file, "Предупреждение: входной поток не содержит данных.\n");
    }

    if (!use_stdin) {
        fclose(in_file);
    }
    fclose(out_file);

    *out_valid = valid_count;
    *out_errors = error_count;
    return 0;
}

int compute_statistics(int valid_count) {
    if (valid_count < 0) {
        return -1;
    }
    return 0;
}