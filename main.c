#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>
#include <string.h>
#include <locale.h>
#include "monitor.h"
#include "stats.h"

int main(void) {
    char input_path[PATH_BUF_SIZE] = DEFAULT_INPUT;
    double q0 = Q0_DEFAULT;
    double dq_max = DQ_DEFAULT;
    int max_measures = N_DEFAULT;
    ViewMode view_mode = VIEW_ALL;
    int menu_choice = -1;
    int scan_res = 0;
    StreamResult stream_res = { 0, 0, 0 };
    static double q_values[N_LIMIT_MAX];
    int q_count = 0;

    setlocale(LC_CTYPE, "");

    printf("[ПРОГРАММА: ИНИЦИАЛИЗАЦИЯ]\n");
    printf("==========================================================================\n");
    printf("Система мониторинга расхода продукта в реакторе (Вариант 11)\n");
    printf("Назначение: расчёт показателя Q(X), контроль отклонений и анализ потока.\n");
    printf("==========================================================================\n\n");

    if (!run_self_tests() || !run_stats_self_tests()) {
        fprintf(stderr, "Критическая ошибка: самопроверка модели или статистики не пройдена!\n");
        return 1;
    }
    printf("[Самоконтроль] Базовые тесты модели (%d из %d) и статистики: ПРОЙДЕНЫ\n",
        TESTS_TOTAL, TESTS_TOTAL);

    while (menu_choice != 0) {
        printf("\n==================== ГЛАВНОЕ МЕНЮ ====================\n");
        printf("Текущие настройки: источник='%s', Q0=%.2f, dQ=%.2f, N=%d, вывод=%s\n",
            (strcmp(input_path, "-") == 0) ? "stdin" : input_path,
            q0, dq_max, max_measures,
            (view_mode == VIEW_ALL) ? "все" : "только отклонения");
        printf("Накоплено корректных измерений Q[]: %d\n", q_count);
        printf("1. Задать источник данных (имя файла или '-' для stdin)\n");
        printf("2. Настроить пороги контроля (Q0, dQ_max) и лимит N\n");
        printf("3. Выбрать режим вывода в консоль (1 - все, 2 - отклонения)\n");
        printf("4. Запустить потоковую обработку\n");
        printf("5. Рассчитать статистику по накопленным значениям Q[]\n");
        printf("0. Выход\n");
        printf("Выберите пункт меню: ");

        scan_res = scanf("%d", &menu_choice);
        if (scan_res == EOF) {
            printf("\nЗавершение работы программы (EOF).\n");
            break;
        }
        if (scan_res != 1) {
            if (scanf("%*[^\n]") == EOF) {
                /* Достигнут конец потока */
            }
            fprintf(stderr, "Ошибка ввода пункта меню! Ожидается число.\n");
            menu_choice = -1;
            continue;
        }

        if (menu_choice == 1) {
            printf("Введите имя файла (или '-' для чтения из stdin): ");
            if (scanf("%255s", input_path) != 1) {
                fprintf(stderr, "Ошибка чтения имени источника!\n");
                strcpy(input_path, DEFAULT_INPUT);
            }
        }
        else if (menu_choice == 2) {
            q0 = read_double_in_range("Введите целевое Q0", Q0_LIMIT_MIN, Q0_LIMIT_MAX, Q0_DEFAULT);
            dq_max = read_double_in_range("Введите допуск dQ_max", DQ_LIMIT_MIN, DQ_LIMIT_MAX, DQ_DEFAULT);
            max_measures = read_int_in_range("Введите лимит измерений N", N_LIMIT_MIN, N_LIMIT_MAX, N_DEFAULT);
        }
        else if (menu_choice == 3) {
            view_mode = (ViewMode)read_int_in_range(
                "Режим вывода (1 - все измерения, 2 - только отклонения)",
                VIEW_ALL, VIEW_DEVIATIONS, VIEW_ALL);
        }
        else if (menu_choice == 4) {
            stream_res = process_stream(input_path, q0, dq_max, max_measures,
                view_mode, q_values, N_LIMIT_MAX);
            if (stream_res.status == 0) {
                q_count = stream_res.valid;
                printf("--------------------------------------------------------------------------\n");
                printf("[ПРОГРАММА: КОНЕЦ (ОСТАНОВ)]\n");
                printf("Достигнут конец обработки. Успешно: %d | Ошибок в записях: %d\n",
                    stream_res.valid, stream_res.errors);
                printf("Полный отчет сохранен в файл '%s'.\n", OUTPUT_FILE);
            }
        }
        else if (menu_choice == 5) {
            StatsResult st;
            int start_idx = STATS_SLICE_START;
            int end_idx = STATS_SLICE_END;

            if (q_count <= 0) {
                fprintf(stderr, "Ошибка: массив Q[] пуст. Сначала запустите потоковую обработку (пункт 4).\n");
                continue;
            }
            if (q_count < STATS_SLICE_END) {
                printf("Примечание: накоплено %d измерений (меньше требуемых %d для среза Q[%d..%d]).\n",
                    q_count, STATS_SLICE_END, STATS_SLICE_START, STATS_SLICE_END);
                printf("Расчёт выполняется по всем доступным измерениям Q[1..%d].\n", q_count);
                start_idx = 1;
                end_idx = q_count;
            }

            st = analyze_q_slice(q_values, q_count, start_idx, end_idx);
            print_stats_report(stdout, st, start_idx, end_idx);
        }
        else if (menu_choice == 0) {
            printf("Завершение работы программы.\n");
        }
        else {
            fprintf(stderr, "Неизвестный пункт меню. Выберите от 0 до 5.\n");
        }
    }

    return 0;
}
