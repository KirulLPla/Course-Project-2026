#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "monitor.h"
#include "stats.h"
#include <math.h>
#include <string.h>

/**
 * @brief Вычисляет показатель расхода продукта Q(X) по кусочной модели (Вариант 11).
 * @param x Входное значение расхода продукта.
 * @return Рассчитанное значение показателя Q(X).
 */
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

/**
 * @brief Определяет состояние технологического процесса по отклонению Q от Q0.
 * @param q Текущее значение показателя Q.
 * @param q0 Целевое базовое значение Q0.
 * @param dq_max Допустимое отклонение от Q0.
 * @return Состояние процесса (STATE_NORMAL, STATE_WARNING или STATE_ALARM).
 */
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

/**
 * @brief Считывает очередное значение X из потока через fscanf и проверяет ОДЗ.
 * @param stream Открытый поток ввода (файл или stdin).
 * @return Структура ParseResult с кодом результата и считанным значением X.
 */
ParseResult read_and_validate_value(FILE* stream) {
    ParseResult res = { PARSE_EOF, 0.0 };
    int items = 0;

    if (stream == NULL) {
        res.code = PARSE_FORMAT;
        return res;
    }

    items = fscanf(stream, "%lf", &res.value);
    if (items == EOF) {
        res.code = PARSE_EOF;
        return res;
    }
    if (items != 1) {
        if (fscanf(stream, "%*[^\n]") == EOF) {
            /* Достигнут конец потока после некорректной записи */
        }
        res.code = PARSE_FORMAT;
        return res;
    }
    if (res.value < X_MIN || res.value > X_MAX) {
        res.code = PARSE_RANGE;
        return res;
    }

    res.code = PARSE_OK;
    return res;
}

/**
 * @brief Выполняет самопроверку математической модели Q(X) и логики контроля.
 * @return 1, если все контрольные тесты пройдены, иначе 0.
 */
int run_self_tests(void) {
    const struct {
        double x;
        double expected_q;
        ProcessState expected_state;
    } tests[TESTS_TOTAL] = {
        { TEST_X1, TEST_Q1, STATE_NORMAL },
        { TEST_X2, TEST_Q2, STATE_WARNING },
        { TEST_X3, TEST_Q3, STATE_ALARM }
    };
    int passed = 0;
    int i = 0;

    for (i = 0; i < TESTS_TOTAL; i++) {
        double q = calculate_q(tests[i].x);
        ProcessState st = check_control(q, Q0_DEFAULT, DQ_DEFAULT);
        if (fabs(q - tests[i].expected_q) < EPS && st == tests[i].expected_state) {
            passed = passed + 1;
        }
    }
    return (passed == TESTS_TOTAL) ? 1 : 0;
}

/**
 * @brief Открывает входной поток (файл по пути или stdin при значении "-").
 * @param path Путь к файлу или строка "-" для чтения из stdin.
 * @return Указатель на открытый поток FILE* или NULL при ошибке открытия.
 */
FILE* open_input_stream(const char* path) {
    FILE* stream = NULL;

    if (path == NULL) {
        fprintf(stderr, "Ошибка: не задан путь к источнику данных.\n");
        return NULL;
    }

    if (strcmp(path, "-") == 0 || path[0] == '\0') {
        fprintf(stderr, "Ожидание ввода из stdin (вводите X, Ctrl+Z / Ctrl+D для завершения)...\n");
        return stdin;
    }

    stream = fopen(path, "r");
    if (stream == NULL) {
        perror("Ошибка открытия входного файла");
    }
    return stream;
}

/**
 * @brief Выводит в указанный поток запись измерения либо диагностику ошибки.
 * @param out Поток вывода (stdout, stderr или выходной файл).
 * @param line_num Порядковый номер считанной записи.
 * @param parse_res Код результата разбора (PARSE_OK, PARSE_FORMAT или PARSE_RANGE).
 * @param x Считанное значение X.
 * @param q Рассчитанное значение показателя Q(X).
 * @param state Определённое состояние процесса.
 * @param diff Модуль отклонения |Q - Q0|.
 * @param dq_max Допустимое отклонение от Q0.
 */
void print_record(FILE* out, int line_num, int parse_res, double x, double q,
    ProcessState state, double diff, double dq_max) {
    if (parse_res == PARSE_FORMAT) {
        fprintf(out, "Строка %2d | ОШИБКА ФОРМАТА: некорректная запись в потоке\n", line_num);
        return;
    }
    if (parse_res == PARSE_RANGE) {
        fprintf(out, "Строка %2d | X = %6.2f | ОШИБКА ОДЗ: вне диапазона [%.1f; %.1f]\n",
            line_num, x, X_MIN, X_MAX);
        return;
    }

    if (state == STATE_NORMAL) {
        fprintf(out, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: НОРМА (|Q-Q0|=%.2f <= %.2f)\n",
            line_num, x, q, diff, dq_max);
    }
    else if (state == STATE_WARNING) {
        fprintf(out, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ПРЕДУПРЕЖДЕНИЕ (|Q-Q0|=%.2f > dQ=%.2f)\n",
            line_num, x, q, diff, dq_max);
    }
    else if (q < Q_MIN_SAFE) {
        fprintf(out, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА! (Q=%.2f < Q_min=%.2f)\n",
            line_num, x, q, q, Q_MIN_SAFE);
    }
    else {
        fprintf(out, "Строка %2d | X = %6.2f | Q = %6.2f | STATE: ТРЕВОГА! (|Q-Q0|=%.2f > %.2f)\n",
            line_num, x, q, diff, DQ_ALARM);
    }
}

/**
 * @brief Запрашивает вещественное число в заданном диапазоне с возвратом значения по умолчанию.
 * @param prompt Текст приглашения для ввода.
 * @param min_val Минимально допустимое значение.
 * @param max_val Максимально допустимое значение.
 * @param default_val Значение по умолчанию при ошибке ввода или выходе за диапазон.
 * @return Корректное значение из [min_val; max_val] либо default_val.
 */
double read_double_in_range(const char* prompt, double min_val, double max_val,
    double default_val) {
    double val = default_val;
    int items = 0;

    printf("%s [%.1f..%.1f]: ", prompt, min_val, max_val);
    items = scanf("%lf", &val);
    if (items == 0) {
        if (scanf("%*[^\n]") == EOF) {
            /* Достигнут конец потока */
        }
    }
    if (items != 1 || val < min_val || val > max_val) {
        fprintf(stderr, "Ошибка: недопустимое значение, возвращено %.1f\n", default_val);
        return default_val;
    }
    return val;
}

/**
 * @brief Запрашивает целое число в заданном диапазоне с возвратом значения по умолчанию.
 * @param prompt Текст приглашения для ввода.
 * @param min_val Минимально допустимое значение.
 * @param max_val Максимально допустимое значение.
 * @param default_val Значение по умолчанию при ошибке ввода или выходе за диапазон.
 * @return Корректное значение из [min_val; max_val] либо default_val.
 */
int read_int_in_range(const char* prompt, int min_val, int max_val, int default_val) {
    int val = default_val;
    int items = 0;

    printf("%s [%d..%d]: ", prompt, min_val, max_val);
    items = scanf("%d", &val);
    if (items == 0) {
        if (scanf("%*[^\n]") == EOF) {
            /* Достигнут конец потока */
        }
    }
    if (items != 1 || val < min_val || val > max_val) {
        fprintf(stderr, "Ошибка: недопустимое значение, возвращено %d\n", default_val);
        return default_val;
    }
    return val;
}

/**
 * @brief Выполняет потоковую обработку, накопление Q[] и вывод статистики в консоль и отчёт.
 * @param input_path Путь к входному файлу или "-" для чтения из stdin.
 * @param q0 Целевое базовое значение Q0.
 * @param dq_max Допустимое отклонение от Q0.
 * @param max_measures Максимальное количество корректных измерений N.
 * @param view_mode Режим вывода в консоль (все или только отклонения).
 * @param q_values Указатель на массив для накопления корректных значений Q.
 * @param q_capacity Вместимость массива q_values.
 * @return Структура StreamResult со счётчиками обработанных/сохранённых записей и статусом.
 */
StreamResult process_stream(const char* input_path, double q0, double dq_max,
    int max_measures, ViewMode view_mode, double* q_values, int q_capacity) {
    StreamResult res = { 0, 0, 0, -1 };
    FILE* in_file = NULL;
    FILE* out_file = NULL;
    const char* source_label = NULL;
    int use_stdin = 0;
    int record_num = 0;
    double q = 0.0;
    double diff = 0.0;
    ParseResult parsed = { PARSE_EOF, 0.0 };
    ProcessState state = STATE_NORMAL;
    StatsResult stats = { 0.0, 0.0, 0.0, 0.0, 0, 0, 0, 0 };

    if (input_path == NULL) {
        return res;
    }

    use_stdin = (strcmp(input_path, "-") == 0 || input_path[0] == '\0');
    in_file = open_input_stream(input_path);
    if (in_file == NULL) {
        return res;
    }

    out_file = fopen(OUTPUT_FILE, "w");
    if (out_file == NULL) {
        perror("Ошибка создания выходного файла");
        if (!use_stdin) {
            fclose(in_file);
        }
        return res;
    }

    source_label = use_stdin ? "stdin" : input_path;
    printf("\n[ПРОГРАММА: РАБОТА] Потоковая обработка '%s'...\n", source_label);
    printf("Параметры: Q0 = %.2f | dQ_max = %.2f | Лимит N = %d\n", q0, dq_max, max_measures);
    printf("--------------------------------------------------------------------------\n");

    fprintf(out_file, "Протокол мониторинга | Источник: %s | Q0 = %.2f, dQ_max = %.2f, N = %d\n",
        source_label, q0, dq_max, max_measures);
    fprintf(out_file, "--------------------------------------------------------------------------\n");

    while (res.valid < max_measures) {
        parsed = read_and_validate_value(in_file);
        if (parsed.code == PARSE_EOF) {
            break;
        }

        record_num = record_num + 1;
        if (parsed.code != PARSE_OK) {
            res.errors = res.errors + 1;
            print_record(stderr, record_num, parsed.code, parsed.value, 0.0, STATE_NORMAL, 0.0, dq_max);
            print_record(out_file, record_num, parsed.code, parsed.value, 0.0, STATE_NORMAL, 0.0, dq_max);
            continue;
        }

        q = calculate_q(parsed.value);
        state = check_control(q, q0, dq_max);
        diff = fabs(q - q0);
        res.stored = accumulate_q(q, q_values, res.stored, q_capacity);
        res.valid = res.valid + 1;

        if (view_mode == VIEW_ALL || state != STATE_NORMAL) {
            print_record(stdout, record_num, PARSE_OK, parsed.value, q, state, diff, dq_max);
        }
        print_record(out_file, record_num, PARSE_OK, parsed.value, q, state, diff, dq_max);
    }

    if (record_num == 0) {
        fprintf(stderr, "Предупреждение: входной поток '%s' пуст или не содержит данных!\n", source_label);
        fprintf(out_file, "Предупреждение: входной поток не содержит данных.\n");
    }
    else if (res.stored > 0) {
        stats = compute_variant_stats(q_values, res.stored);
        print_stats(stdout, stats);
        print_stats(out_file, stats);
    }

    if (!use_stdin) {
        fclose(in_file);
    }
    fclose(out_file);

    res.status = 0;
    return res;
}
