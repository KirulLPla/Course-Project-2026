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
#define PATH_BUF_SIZE  256
#define TEST_X1        30.0
#define TEST_Q1        51.04
#define TEST_X2        25.0
#define TEST_Q2        63.89
#define TEST_X3        20.0
#define TEST_Q3        0.00
#define TESTS_TOTAL    3
#define PARSE_EOF      0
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
    int code;
    double value;
} ParseResult;

typedef struct {
    int valid;
    int stored;
    int errors;
    int status;
} StreamResult;

/**
 * @brief Вычисляет показатель расхода продукта Q(X) по кусочной модели (Вариант 11).
 * @param x Входное значение расхода продукта.
 * @return Рассчитанное значение показателя Q(X).
 */
double calculate_q(double x);

/**
 * @brief Определяет состояние технологического процесса по отклонению Q от Q0.
 * @param q Текущее значение показателя Q.
 * @param q0 Целевое базовое значение Q0.
 * @param dq_max Допустимое отклонение от Q0.
 * @return Состояние процесса (STATE_NORMAL, STATE_WARNING или STATE_ALARM).
 */
ProcessState check_control(double q, double q0, double dq_max);

/**
 * @brief Считывает очередное значение X из потока через fscanf и проверяет ОДЗ.
 * @param stream Открытый поток ввода (файл или stdin).
 * @return Структура ParseResult с кодом результата и считанным значением X.
 */
ParseResult read_and_validate_value(FILE* stream);

/**
 * @brief Выполняет самопроверку математической модели Q(X) и логики контроля.
 * @return 1, если все контрольные тесты пройдены, иначе 0.
 */
int run_self_tests(void);

/**
 * @brief Открывает входной поток (файл по пути или stdin при значении "-").
 * @param path Путь к файлу или строка "-" для чтения из stdin.
 * @return Указатель на открытый поток FILE* или NULL при ошибке открытия.
 */
FILE* open_input_stream(const char* path);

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
    ProcessState state, double diff, double dq_max);

/**
 * @brief Запрашивает вещественное число в заданном диапазоне с возвратом значения по умолчанию.
 * @param prompt Текст приглашения для ввода.
 * @param min_val Минимально допустимое значение.
 * @param max_val Максимально допустимое значение.
 * @param default_val Значение по умолчанию при ошибке ввода или выходе за диапазон.
 * @return Корректное значение из [min_val; max_val] либо default_val.
 */
double read_double_in_range(const char* prompt, double min_val, double max_val,
    double default_val);

/**
 * @brief Запрашивает целое число в заданном диапазоне с возвратом значения по умолчанию.
 * @param prompt Текст приглашения для ввода.
 * @param min_val Минимально допустимое значение.
 * @param max_val Максимально допустимое значение.
 * @param default_val Значение по умолчанию при ошибке ввода или выходе за диапазон.
 * @return Корректное значение из [min_val; max_val] либо default_val.
 */
int read_int_in_range(const char* prompt, int min_val, int max_val, int default_val);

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
    int max_measures, ViewMode view_mode, double* q_values, int q_capacity);

#endif
