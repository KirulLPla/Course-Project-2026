#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define X_MIN        5.0
#define X_MAX        70.0
#define X_NORM_LO    25.0
#define X_NORM_HI    48.0
#define X_CENTER     36.5
#define Q0           45.0
#define DQ_MAX       11.0
#define DQ_ALARM     25.0
#define Q_MIN_SAFE   10.0
#define N_MEASURES   70
#define EPS          0.01

#define K_LOW        2.0
#define B_LOW        10.0
#define DIV_MID      7.0
#define K_HIGH       3.0
#define B_HIGH       55.0

#define TEST_X1      30.0
#define TEST_Q1      51.04
#define TEST_X2      25.0
#define TEST_Q2      63.89
#define TEST_X3      20.0
#define TEST_Q3      0.00
#define TESTS_TOTAL  3

#define STATE_NORMAL  1
#define STATE_WARNING 2
#define STATE_ALARM   3

int setup_console(void);
int read_and_validate_x(double* x);
double calculate_q(double x);
int check_control(double q);
int run_self_tests(void);

int process_series(int n);
int compute_statistics(int n);

int main(void) {
    double x = 0.0;
    double q = 0.0;
    int state = 0;
    int input_status = 0;
    int passed_tests = 0;

    setup_console();

    printf("=====================================================\n");
    printf("Система мониторинга расхода продукта в реакторе\n");
    printf("Вводит X (л/мин), вычисляет Q(X) и определяет состояние.\n");
    printf("=====================================================\n\n");

    printf("[Тест 1 - Норма]   X = %.2f -> Q = %.2f (ожид. %.2f) | STATE = %d\n",
        TEST_X1, calculate_q(TEST_X1), TEST_Q1, check_control(calculate_q(TEST_X1)));
    printf("[Тест 2 - Граница] X = %.2f -> Q = %.2f (ожид. %.2f) | STATE = %d\n",
        TEST_X2, calculate_q(TEST_X2), TEST_Q2, check_control(calculate_q(TEST_X2)));
    printf("[Тест 3 - Авария]  X = %.2f -> Q = %.2f (ожид. %.2f)  | STATE = %d\n",
        TEST_X3, calculate_q(TEST_X3), TEST_Q3, check_control(calculate_q(TEST_X3)));

    passed_tests = run_self_tests();
    printf("Пройдено автотестов: %d из %d\n\n", passed_tests, TESTS_TOTAL);
    if (passed_tests != TESTS_TOTAL) {
        printf("Ошибка: обнаружены расхождения в контрольных тестах!\n");
        return 1;
    }

    printf("Введите расход X (от %.1f до %.1f л/мин): ", X_MIN, X_MAX);
    input_status = read_and_validate_x(&x);
    if (input_status == 0) {
        printf("Ошибка: введено не число!\n");
        return 1;
    }
    if (input_status == -1) {
        printf("Ошибка: значение X = %.2f вне допустимого диапазона [%.1f; %.1f]!\n",
            x, X_MIN, X_MAX);
        return 1;
    }

    q = calculate_q(x);

    state = check_control(q);

    printf("\n--- Результаты мониторинга ---\n");
    printf("Расход X = %.2f л/мин\n", x);
    printf("Значение Q = %.2f\n", q);

    if (state == STATE_NORMAL) {
        printf("STATE: НОРМА (|Q - Q0| <= %.2f)\n", DQ_MAX);
    }
    else if (state == STATE_WARNING) {
        printf("STATE: ПРЕДУПРЕЖДЕНИЕ (отклонение |Q - Q0| > %.2f)\n", DQ_MAX);
    }
    else {
        printf("STATE: ТРЕВОГА (критическое отклонение показателя Q)\n");
    }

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

int read_and_validate_x(double* x) {
    if (x == NULL) {
        return 0;
    }
    if (scanf("%lf", x) != 1) {
        return 0;
    }
    if (*x < X_MIN || *x > X_MAX) {
        return -1;
    }
    return 1;
}

double calculate_q(double x) {
    if (x < X_NORM_LO) {
        return K_LOW * (x - X_NORM_LO) + B_LOW;
    }
    else if (x <= X_NORM_HI) {
        return pow(x - X_CENTER, 2.0) / DIV_MID + Q0;
    }
    else {
        return K_HIGH * sqrt(x - X_NORM_HI + 1.0) + B_HIGH;
    }
}

int check_control(double q) {
    double diff = fabs(q - Q0);

    if (diff <= DQ_MAX) {
        return STATE_NORMAL;
    }
    else if (diff <= DQ_ALARM && q >= Q_MIN_SAFE) {
        return STATE_WARNING;
    }
    else {
        return STATE_ALARM;
    }
}

int run_self_tests(void) {
    int passed = 0;
    double q1 = calculate_q(TEST_X1);
    double q2 = calculate_q(TEST_X2);
    double q3 = calculate_q(TEST_X3);

    if (fabs(q1 - TEST_Q1) < EPS && check_control(q1) == STATE_NORMAL) {
        passed = passed + 1;
    }
    if (fabs(q2 - TEST_Q2) < EPS && check_control(q2) == STATE_WARNING) {
        passed = passed + 1;
    }
    if (fabs(q3 - TEST_Q3) < EPS && check_control(q3) == STATE_ALARM) {
        passed = passed + 1;
    }
    return passed;
}

int process_series(int n) {
    (void)n;
    return 0;
}

int compute_statistics(int n) {
    (void)n;
    return 0;
}
