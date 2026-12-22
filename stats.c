#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "stats.h"
#include <math.h>

/**
 * @brief Добавляет корректное значение Q в массив накопления.
 * @param q Рассчитанное значение показателя Q.
 * @param arr Указатель на массив для накопления значений Q.
 * @param count Текущее количество сохранённых элементов.
 * @param limit Максимальная вместимость массива.
 * @return Новое количество сохранённых элементов.
 */
int accumulate_q(double q, double* arr, int count, int limit) {
    if (arr == NULL || count < 0 || count >= limit) {
        return count;
    }

    arr[count] = q;
    return count + 1;
}

/**
 * @brief Вычисляет среднее, минимум, максимум и размах за один проход по массиву.
 * @param q Указатель на начало массива вещественных чисел.
 * @param n Количество элементов в массиве (n > 0).
 * @return Структура StatsResult с рассчитанными характеристиками и флагом валидности.
 */
StatsResult compute_stats(const double* q, int n) {
    StatsResult res = { 0.0, 0.0, 0.0, 0.0, 0, 0, 0, 0 };
    double sum = 0.0;
    double min_val = 0.0;
    double max_val = 0.0;
    int i = 0;

    if (q == NULL || n <= 0) {
        return res;
    }

    min_val = q[0];
    max_val = q[0];
    sum = q[0];

    for (i = 1; i < n; i++) {
        if (q[i] < min_val) {
            min_val = q[i];
        }
        if (q[i] > max_val) {
            max_val = q[i];
        }
        sum += q[i];
    }

    res.mean = sum / (double)n;
    res.min = min_val;
    res.max = max_val;
    res.range = max_val - min_val;
    res.count = n;
    res.start_index = 1;
    res.end_index = n;
    res.is_valid = 1;

    return res;
}

/**
 * @brief Выполняет статистический анализ среза Q[start_1based..end_1based].
 * @param q_arr Указатель на массив накопленных корректных значений Q.
 * @param total_count Общее количество накопленных значений в массиве.
 * @param start_1based Начальный номер элемента (1-based, включительно).
 * @param end_1based Конечный номер элемента (1-based, включительно).
 * @return Структура StatsResult с рассчитанными характеристиками и границами среза.
 */
StatsResult compute_stats_slice(const double* q_arr, int total_count,
    int start_1based, int end_1based) {
    StatsResult res = { 0.0, 0.0, 0.0, 0.0, 0, 0, 0, 0 };
    int start_idx = start_1based - 1;
    int slice_len = 0;

    if (q_arr == NULL || total_count <= 0) {
        return res;
    }
    if (start_1based < 1 || end_1based < start_1based || end_1based > total_count) {
        return res;
    }

    slice_len = end_1based - start_1based + 1;
    res = compute_stats(&q_arr[start_idx], slice_len);
    res.start_index = start_1based;
    res.end_index = end_1based;

    return res;
}

/**
 * @brief Выбирает срез Q[21..39] (либо Q[1..total_count] при нехватке записей) и считает статистику.
 * @param q_arr Указатель на массив накопленных корректных значений Q.
 * @param total_count Общее количество накопленных значений в массиве.
 * @return Структура StatsResult с результатами расчёта и фактическими границами среза.
 */
StatsResult compute_variant_stats(const double* q_arr, int total_count) {
    StatsResult res = { 0.0, 0.0, 0.0, 0.0, 0, 0, 0, 0 };

    if (q_arr == NULL || total_count <= 0) {
        return res;
    }

    if (total_count >= STATS_SLICE_END) {
        return compute_stats_slice(q_arr, total_count, STATS_SLICE_START, STATS_SLICE_END);
    }

    return compute_stats_slice(q_arr, total_count, 1, total_count);
}

/**
 * @brief Выводит результаты статистического анализа в указанный поток.
 * @param out Поток вывода (например, stdout или файл отчёта).
 * @param stats Структура StatsResult с результатами расчёта.
 */
void print_stats(FILE* out, StatsResult stats) {
    if (out == NULL || !stats.is_valid) {
        return;
    }

    if (stats.start_index == 1 && stats.end_index < STATS_SLICE_END) {
        fprintf(out, "\nПримечание: доступно записей: %d (меньше %d для среза Q[%d..%d]).\n",
            stats.count, STATS_SLICE_END, STATS_SLICE_START, STATS_SLICE_END);
        fprintf(out, "Расчёт выполняется по всем доступным измерениям Q[1..%d].\n",
            stats.end_index);
    }

    fprintf(out, "\n[СТАТИСТИЧЕСКИЙ АНАЛИЗ] Срез Q[%d..%d] (элементов: %d):\n",
        stats.start_index, stats.end_index, stats.count);
    fprintf(out, "--------------------------------------------------------------------------\n");
    fprintf(out, "Среднее арифметическое : %8.2f\n", stats.mean);
    fprintf(out, "Минимальное значение   : %8.2f\n", stats.min);
    fprintf(out, "Максимальное значение  : %8.2f\n", stats.max);
    fprintf(out, "Размах (max - min)     : %8.2f\n", stats.range);
    fprintf(out, "--------------------------------------------------------------------------\n");
}

/**
 * @brief Запускает встроенные модульные тесты функций накопления и статистики.
 * @return 1, если все тесты пройдены успешно, иначе 0.
 */
int run_stats_self_tests(void) {
    double buf[2] = { 0.0, 0.0 };
    const double single[1] = { 45.00 };
    const double sample[5] = { 10.0, 20.0, 30.0, 40.0, 50.0 };
    const double neg_sample[3] = { -30.0, -10.0, 0.0 };
    int count = 0;
    StatsResult r;

    count = accumulate_q(12.5, buf, count, 2);
    count = accumulate_q(25.0, buf, count, 2);
    count = accumulate_q(99.0, buf, count, 2);
    if (count != 2 || fabs(buf[0] - 12.5) >= STATS_EPS || fabs(buf[1] - 25.0) >= STATS_EPS) {
        return 0;
    }
    if (accumulate_q(1.0, NULL, 0, 2) != 0) {
        return 0;
    }

    r = compute_stats(NULL, 0);
    if (r.is_valid != 0) {
        return 0;
    }
    r = compute_stats_slice(sample, 5, 0, 3);
    if (r.is_valid != 0) {
        return 0;
    }
    r = compute_stats_slice(sample, 5, 4, 2);
    if (r.is_valid != 0) {
        return 0;
    }
    r = compute_stats_slice(sample, 5, 1, 6);
    if (r.is_valid != 0) {
        return 0;
    }

    r = compute_stats_slice(single, 1, 1, 1);
    if (!r.is_valid || r.count != 1 ||
        fabs(r.mean - 45.0) >= STATS_EPS ||
        fabs(r.min - 45.0) >= STATS_EPS ||
        fabs(r.max - 45.0) >= STATS_EPS ||
        fabs(r.range - 0.0) >= STATS_EPS) {
        return 0;
    }

    r = compute_stats_slice(sample, 5, 2, 4);
    if (!r.is_valid || r.count != 3 ||
        r.start_index != 2 || r.end_index != 4 ||
        fabs(r.mean - 30.0) >= STATS_EPS ||
        fabs(r.min - 20.0) >= STATS_EPS ||
        fabs(r.max - 40.0) >= STATS_EPS ||
        fabs(r.range - 20.0) >= STATS_EPS) {
        return 0;
    }

    r = compute_stats_slice(neg_sample, 3, 1, 3);
    if (!r.is_valid || r.count != 3 ||
        fabs(r.mean - (-40.0 / 3.0)) >= STATS_EPS ||
        fabs(r.min - (-30.0)) >= STATS_EPS ||
        fabs(r.max - 0.0) >= STATS_EPS ||
        fabs(r.range - 30.0) >= STATS_EPS) {
        return 0;
    }

    return 1;
}
