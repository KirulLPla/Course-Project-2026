#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define X_MIN          5.0
#define X_MAX          70.0
#define X_NORM_LO      25.0
#define X_NORM_HI      48.0
#define X_CENTER       36.5
#define Q0_DEFAULT     45.0
#define DQ_DEFAULT     11.0
#define DQ_ALARM       25.0
#define Q_MIN_SAFE     10.0
#define N_MEASURES     70
#define EPS            0.01

#define K_LOW          2.0
#define B_LOW          10.0
#define DIV_MID        7.0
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

#define STATE_NORMAL   1
#define STATE_WARNING  2
#define STATE_ALARM    3

#define PARSE_EMPTY    0
#define PARSE_OK       1
#define PARSE_FORMAT  -1
#define PARSE_RANGE   -2

#define DEFAULT_INPUT  "input.txt"
#define OUTPUT_FILE    "output.txt"

int setup_console(void);
double calculate_q(double x);
int check_control(double q, double q0, double dq_max);
int parse_and_validate_line(const char* line, double* x);
int configure_parameters(int mode, double custom_q0, double custom_dq, double* q0, double* dq_max);
int run_self_tests(void);

int compute_statistics(int count);

int main(void) {
    double q0 = Q0_DEFAULT;
    double dq_max = DQ_DEFAULT;
    double user_q0 = Q0_DEFAULT;
    double user_dq = DQ_DEFAULT;

    int file_mode = 1;
    int param_mode = 1;
    int view_mode = 1;

    char input_path[PATH_BUF_SIZE] = DEFAULT_INPUT;
    char line_buf[LINE_BUF_SIZE];

    FILE* in_file = NULL;
    FILE* out_file = NULL;

    int line_num = 0;
    int valid_count = 0;
    int error_count = 0;
    int non_empty_lines = 0;

    double x = 0.0;
    double q = 0.0;
    int parse_res = 0;
    int state = 0;

    setup_console();

    printf("[ПРОГРАММА: ИНИЦИАЛИЗАЦИЯ]\n");
    printf("=============================================================\n");
    printf("Система мониторинга расхода продукта в реакторе (Вариант 11)\n");
    printf("Этап КТ3: Чтение из файла, потоковый контроль и интерфейс.\n");
    printf("=============================================================\n\n");

    if (run_self_tests() != TESTS_TOTAL) {
        fprintf(stderr, "Критическая ошибка: самопроверка формулы Q(X) не пройдена!\n");
        return 1;
    }
    printf("[Самоконтроль] Базовые тесты модели (%d из %d): ПРОЙДЕНЫ\n\n", TESTS_TOTAL, TESTS_TOTAL);

    printf("--- Настройка параметров работы ---\n");
    printf("1. Входной файл (1 - '%s' по умолчанию, 2 - указать имя файла): ", DEFAULT_INPUT);
    if (scanf("%d", &file_mode) != 1 || (file_mode != 1 && file_mode != 2)) {
        fprintf(stderr, "Ошибка ввода режима выбора файла!\n");
        return 1;
    }
    if (file_mode == 2) {
        printf("   Введите имя входного файла (без пробелов): ");
        if (scanf("%255s", input_path) != 1) {
            fprintf(stderr, "Ошибка чтения имени файла!\n");
            return 1;
        }
    }

    printf("2. Пороги контроля (1 - стандартные Q0=%.1f, dQ=%.1f; 2 - задать вручную): ",
        Q0_DEFAULT, DQ_DEFAULT);
    if (scanf("%d", &param_mode) != 1) {
        fprintf(stderr, "Ошибка ввода режима параметров!\n");
        return 1;
    }
    if (param_mode == 2) {
        printf("   Введите целевое Q0 [%.1f..%.1f]: ", Q0_LIMIT_MIN, Q0_LIMIT_MAX);
        if (scanf("%lf", &user_q0) != 1) {
            fprintf(stderr, "Ошибка ввода Q0!\n");
            return 1;
        }
        printf("   Введите допуск dQ_max [%.1f..%.1f]: ", DQ_LIMIT_MIN, DQ_LIMIT_MAX);
        if (scanf("%lf", &user_dq) != 1) {
            fprintf(stderr, "Ошибка ввода dQ_max!\n");
            return 1;
        }
    }
    if (configure_parameters(param_mode, user_q0, user_dq, &q0, &dq_max) != 0) {
        fprintf(stderr, "Ошибка: заданы недопустимые значения параметров контроля!\n");
        return 1;
    }

    printf("3. Режим вывода в консоль (1 - все измерения, 2 - только предупреждения и тревоги): ");
    if (scanf("%d", &view_mode) != 1 || (view_mode != 1 && view_mode != 2)) {
        fprintf(stderr, "Ошибка ввода режима отображения!\n");
        return 1;
    }

    in_file = fopen(input_path, "r");
    if (in_file == NULL) {
        perror("Ошибка открытия входного файла");
        return 1;
    }

    out_file = fopen(OUTPUT_FILE, "w");
    if (out_file == NULL) {
        perror("Ошибка создания выходного файла");
        fclose(in_file);
        return 1;
    }

    printf("\n[ПРОГРАММА: РАБОТА] Потоковая обработка файла '%s'...\n", input_path);
    printf("Параметры: Q0 = %.2f | dQ_max = %.2f | Лимит измерений N = %d\n", q0, dq_max, N_MEASURES);
    printf("-------------------------------------------------------------\n");

    fprintf(out_file, "Протокол потокового мониторинга | Файл: %s | Q0 = %.2f, dQ_max = %.2f\n",
        input_path, q0, dq_max);
    fprintf(out_file, "-------------------------------------------------------------\n");

    while (valid_count < N_MEASURES && fgets(line_buf, sizeof(line_buf), in_file) != NULL) {
        line_num = line_num + 1;
        parse_res = parse_and_validate_line(line_buf, &x);

        if (parse_res == PARSE_EMPTY) {
            continue;
        }
        non_empty_lines = non_empty_lines + 1;

        if (parse_res == PARSE_FORMAT) {
            error_count = error_count + 1;
            printf("Строка %2d | ОШИБКА ФОРМАТА: некорректная запись в файле\n", line_num);
            fprintf(out_file, "Строка %2d | ОШИБКА ФОРМАТА\n", line_num);
            continue;
        }

        if (parse_res == PARSE_RANGE) {
            error_count = error_count + 1;
            printf("Строка %2d | X = %6.2f | ОШИБКА ОДЗ: вне диапазона [%.1f; %.1f]\n",
                line_num, x, X_MIN, X_MAX);
            fprintf(out_file, "Строка %2d | X = %6.2f | ОШИБКА ОДЗ\n", line_num, x);
            continue;
        }

        q = calculate_q(x);
        state = check_control(q, q0, dq_max);
        valid_count = valid_count + 1;

        if (state == STATE_NORMAL) {
            if (view_mode == 1) {
                printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: НОРМА\n", line_num, x, q);
            }
            fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: НОРМА\n", line_num, x, q);
        }
        else if (state == STATE_WARNING) {
            printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: ПРЕДУПРЕЖДЕНИЕ\n", line_num, x, q);
            fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ПРЕДУПРЕЖДЕНИЕ\n", line_num, x, q);
        }
        else {
            printf("Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА!\n", line_num, x, q);
            fprintf(out_file, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА\n", line_num, x, q);
        }
    }

    fclose(in_file);
    fclose(out_file);

    if (non_empty_lines == 0) {
        printf("Предупреждение: входной файл '%s' пуст или не содержит данных!\n", input_path);
    }

    printf("-------------------------------------------------------------\n");
    printf("[ПРОГРАММА: КОНЕЦ (ОСТАНОВ)]\n");
    printf("Достигнут конец обработки. Успешно: %d | Ошибок в записях: %d\n",
        valid_count, error_count);
    printf("Полный отчет сохранен в файл '%s'.\n", OUTPUT_FILE);

    return 0;
}

int setup_console(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    return 1;
#else
    return 0;
#endif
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

double calculate_q(double x) {
    if (x < X_NORM_LO) {
        return K_LOW * (x - X_NORM_LO) + B_LOW;
    }
    else if (x <= X_NORM_HI) {
        return pow(x - X_CENTER, 2.0) / DIV_MID + Q0_DEFAULT;
    }
    else {
        return K_HIGH * sqrt(x - X_NORM_HI + 1.0) + B_HIGH;
    }
}

int check_control(double q, double q0, double dq_max) {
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

int configure_parameters(int mode, double custom_q0, double custom_dq, double* q0, double* dq_max) {
    if (q0 == NULL || dq_max == NULL) {
        return -1;
    }
    if (mode == 1) {
        *q0 = Q0_DEFAULT;
        *dq_max = DQ_DEFAULT;
        return 0;
    }
    if (mode == 2) {
        if (custom_q0 < Q0_LIMIT_MIN || custom_q0 > Q0_LIMIT_MAX ||
            custom_dq < DQ_LIMIT_MIN || custom_dq > DQ_LIMIT_MAX) {
            return -1;
        }
        *q0 = custom_q0;
        *dq_max = custom_dq;
        return 0;
    }
    return -1;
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
    return passed;
}

int compute_statistics(int count) {
    (void)count;
    return 0;
}
