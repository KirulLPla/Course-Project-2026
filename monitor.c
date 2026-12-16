#include "monitor.h"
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
 * @brief Разбирает строку входного потока и проверяет принадлежность X области допустимых значений.
 * @param line Входная текстовая строка.
 * @param x Указатель для записи считанного значения X.
 * @return Код результата разбора (PARSE_OK, PARSE_EMPTY, PARSE_FORMAT, PARSE_RANGE).
 */
int parse_and_validate_line(const char* line, double* x) {
    char extra = '\0';
    int items = 0;

    if (line == NULL || x == NULL) {
        return PARSE_FORMAT;
    }

    items = sscanf(line, " %lf %c", x, &extra);
    if (items == EOF) {
        return PARSE_EMPTY;
    }
    if (items != 1) {
        return PARSE_FORMAT;
    }
    if (*x < X_MIN || *x > X_MAX) {
        return PARSE_RANGE;
    }
    return PARSE_OK;
}

/**
 * @brief Выполняет самопроверку математической модели Q(X) и логики контроля.
 * @return 1, если все контрольные тесты пройдены, иначе 0.
 */
int run_self_tests(void) {
    static const struct {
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
 * @brief Открывает входной поток (файл по указанному пути или стандартный ввод stdin).
 * @param path Путь к файлу или строка "-" для чтения из stdin.
 * @param use_stdin Выходной флаг: 1, если используется stdin, иначе 0.
 * @return Указатель на открытый поток FILE* или NULL при ошибке открытия.
 */
static FILE* open_input_stream(const char* path, int* use_stdin) {
    FILE* stream = NULL;

    if (strcmp(path, "-") == 0 || path[0] == '\0') {
        *use_stdin = 1;
        fprintf(stderr, "Ожидание ввода из stdin (вводите X, Ctrl+Z / Ctrl+D для завершения)...\n");
        return stdin;
    }

    *use_stdin = 0;
    stream = fopen(path, "r");
    if (stream == NULL) {
        perror("Ошибка открытия входного файла");
    }
    return stream;
}

/**
 * @brief Выводит сообщение об ошибке формата или выхода за ОДЗ в stderr и выходной файл.
 * @param out_file Указатель на открытый выходной файл протокола.
 * @param line_num Номер текущей строки во входном потоке.
 * @param parse_res Код ошибки разбора (PARSE_FORMAT или PARSE_RANGE).
 * @param x Считанное значение X (актуально при ошибке ОДЗ).
 */
static void report_error(FILE* out_file, int line_num, int parse_res, double x) {
    if (parse_res == PARSE_FORMAT) {
        fprintf(stderr, "Строка %2d | ОШИБКА ФОРМАТА: некорректная запись в потоке\n", line_num);
        fprintf(out_file, "Строка %2d | ОШИБКА ФОРМАТА\n", line_num);
    }
    else if (parse_res == PARSE_RANGE) {
        fprintf(stderr, "Строка %2d | X = %6.2f | ОШИБКА ОДЗ: вне диапазона [%.1f; %.1f]\n",
            line_num, x, X_MIN, X_MAX);
        fprintf(out_file, "Строка %2d | X = %6.2f | ОШИБКА ОДЗ\n", line_num, x);
    }
}

/**
 * @brief Форматирует и записывает результат одного корректного измерения в указанный поток.
 * @param out Поток вывода (stdout или выходной файл).
 * @param line_num Номер строки во входном потоке.
 * @param x Значение входного параметра X.
 * @param q Рассчитанное значение показателя Q(X).
 * @param state Определённое состояние процесса.
 * @param diff Модуль отклонения |Q - Q0|.
 * @param dq_max Допустимое отклонение от Q0.
 */
static void print_measurement(FILE* out, int line_num, double x, double q,
    ProcessState state, double diff, double dq_max) {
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
 * @brief Выполняет потоковую обработку измерений из файла или stdin и формирует выходной отчёт.
 * @param input_path Путь к входному файлу или "-" для чтения из stdin.
 * @param q0 Целевое базовое значение Q0.
 * @param dq_max Допустимое отклонение от Q0.
 * @param max_measures Максимальное количество корректных измерений N.
 * @param view_mode Режим вывода в консоль (все или только отклонения).
 * @return Структура StreamResult со счётчиками обработанных записей и статусом.
 */
StreamResult process_stream(const char* input_path, double q0, double dq_max,
    int max_measures, ViewMode view_mode) {
    StreamResult res = { 0, 0, -1 };
    FILE* in_file = NULL;
    FILE* out_file = NULL;
    char line_buf[LINE_BUF_SIZE];
    const char* source_label = NULL;
    int use_stdin = 0;
    int line_num = 0;
    int non_empty_lines = 0;
    double x = 0.0;
    double q = 0.0;
    double diff = 0.0;
    int parse_res = 0;
    ProcessState state = STATE_NORMAL;

    if (input_path == NULL) {
        return res;
    }

    in_file = open_input_stream(input_path, &use_stdin);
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

    while (res.valid < max_measures && fgets(line_buf, sizeof(line_buf), in_file) != NULL) {
        line_num = line_num + 1;
        parse_res = parse_and_validate_line(line_buf, &x);

        if (parse_res == PARSE_EMPTY) {
            continue;
        }
        non_empty_lines = non_empty_lines + 1;

        if (parse_res != PARSE_OK) {
            res.errors = res.errors + 1;
            report_error(out_file, line_num, parse_res, x);
            continue;
        }

        q = calculate_q(x);
        state = check_control(q, q0, dq_max);
        diff = fabs(q - q0);
        res.valid = res.valid + 1;

        if (view_mode == VIEW_ALL || state != STATE_NORMAL) {
            print_measurement(stdout, line_num, x, q, state, diff, dq_max);
        }
        print_measurement(out_file, line_num, x, q, state, diff, dq_max);
    }

    if (non_empty_lines == 0) {
        fprintf(stderr, "Предупреждение: входной поток '%s' пуст или не содержит данных!\n", source_label);
        fprintf(out_file, "Предупреждение: входной поток не содержит данных.\n");
    }

    if (!use_stdin) {
        fclose(in_file);
    }
    fclose(out_file);

    res.status = 0;
    return res;
}
