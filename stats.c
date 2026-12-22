#ifndef STATS_H
#define STATS_H

#include <stdio.h>

#define STATS_SLICE_START 21
#define STATS_SLICE_END   39
#define STATS_EPS         0.01

/**
 * @brief Результат статистического анализа среза массива Q[].
 */
typedef struct {
    double mean;       /**< Среднее арифметическое */
    double min;        /**< Минимальное значение */
    double max;        /**< Максимальное значение */
    double range;      /**< Размах (max - min) */
    int count;         /**< Количество обработанных элементов */
    int start_index;   /**< Начальный номер элемента среза (1-based) */
    int end_index;     /**< Конечный номер элемента среза (1-based) */
    int is_valid;      /**< Флаг успешности расчёта (1 — успех, 0 — ошибка/пустой набор) */
} StatsResult;

/**
 * @brief Добавляет корректное значение Q в массив накопления.
 * @param q Рассчитанное значение показателя Q.
 * @param arr Указатель на массив для накопления значений Q.
 * @param count Текущее количество сохранённых элементов.
 * @param limit Максимальная вместимость массива.
 * @return Новое количество сохранённых элементов.
 */
int accumulate_q(double q, double* arr, int count, int limit);

/**
 * @brief Вычисляет среднее, минимум, максимум и размах за один проход по массиву.
 * @param q Указатель на начало массива вещественных чисел.
 * @param n Количество элементов в массиве (n > 0).
 * @return Структура StatsResult с рассчитанными характеристиками и флагом валидности.
 */
StatsResult compute_stats(const double* q, int n);

/**
 * @brief Выполняет статистический анализ среза Q[start_1based..end_1based].
 * @param q_arr Указатель на массив накопленных корректных значений Q.
 * @param total_count Общее количество накопленных значений в массиве.
 * @param start_1based Начальный номер элемента (1-based, включительно).
 * @param end_1based Конечный номер элемента (1-based, включительно).
 * @return Структура StatsResult с рассчитанными характеристиками и границами среза.
 */
StatsResult compute_stats_slice(const double* q_arr, int total_count,
    int start_1based, int end_1based);

/**
 * @brief Выбирает срез Q[21..39] (либо Q[1..total_count] при нехватке записей) и считает статистику.
 * @param q_arr Указатель на массив накопленных корректных значений Q.
 * @param total_count Общее количество накопленных значений в массиве.
 * @return Структура StatsResult с результатами расчёта и фактическими границами среза.
 */
StatsResult compute_variant_stats(const double* q_arr, int total_count);

/**
 * @brief Выводит результаты статистического анализа в указанный поток.
 * @param out Поток вывода (например, stdout или файл отчёта).
 * @param stats Структура StatsResult с результатами расчёта.
 */
void print_stats(FILE* out, StatsResult stats);

/**
 * @brief Запускает встроенные модульные тесты функций накопления и статистики.
 * @return 1, если все тесты пройдены успешно, иначе 0.
 */
int run_stats_self_tests(void);

#endif
