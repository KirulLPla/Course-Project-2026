#include <stdio.h>
#include <string.h>
#include <locale.h>
#include "monitor.h"

int main(void) {
    char input_path[PATH_BUF_SIZE] = DEFAULT_INPUT;
    double q0 = Q0_DEFAULT;
    double dq_max = DQ_DEFAULT;
    int max_measures = N_DEFAULT;
    ViewMode view_mode = VIEW_ALL;
    int raw_mode = 1;
    int menu_choice = -1;
    int ch = 0;
    StreamResult stream_res = { 0, 0, 0 };

    setlocale(LC_CTYPE, "");

    printf("[ПРОГРАММА: ИНИЦИАЛИЗАЦИЯ]\n");
    printf("==========================================================================\n");
    printf("Система мониторинга расхода продукта в реакторе (Вариант 11)\n");
    printf("Назначение: расчёт показателя Q(X), контроль отклонений и анализ потока.\n");
    printf("==========================================================================\n\n");

    if (!run_self_tests()) {
        fprintf(stderr, "Критическая ошибка: самопроверка модели Q(X) не пройдена!\n");
        return 1;
    }
    printf("[Самоконтроль] Базовые тесты модели (%d из %d): ПРОЙДЕНЫ\n",
        TESTS_TOTAL, TESTS_TOTAL);

    while (menu_choice != 0) {
        printf("\n==================== ГЛАВНОЕ МЕНЮ ====================\n");
        printf("Текущие настройки: источник='%s', Q0=%.2f, dQ=%.2f, N=%d, вывод=%s\n",
            (strcmp(input_path, "-") == 0) ? "stdin" : input_path,
            q0, dq_max, max_measures,
            (view_mode == VIEW_ALL) ? "все" : "только отклонения");
        printf("1. Задать источник данных (имя файла или '-' для stdin)\n");
        printf("2. Настроить пороги контроля (Q0, dQ_max) и лимит N\n");
        printf("3. Выбрать режим вывода в консоль (1 - все, 2 - отклонения)\n");
        printf("4. Запустить потоковую обработку\n");
        printf("0. Выход\n");
        printf("Выберите пункт меню: ");

        if (scanf("%d", &menu_choice) != 1) {
            fprintf(stderr, "Ошибка ввода пункта меню! Ожидается число.\n");
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
            menu_choice = -1;
            continue;
        }
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }

        if (menu_choice == 1) {
            printf("Введите имя файла (или '-' для чтения из stdin): ");
            if (scanf("%255s", input_path) != 1) {
                fprintf(stderr, "Ошибка чтения имени источника!\n");
                strcpy(input_path, DEFAULT_INPUT);
            }
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }
        else if (menu_choice == 2) {
            printf("Введите целевое Q0 [%.1f..%.1f]: ", Q0_LIMIT_MIN, Q0_LIMIT_MAX);
            if (scanf("%lf", &q0) != 1 || q0 < Q0_LIMIT_MIN || q0 > Q0_LIMIT_MAX) {
                fprintf(stderr, "Ошибка: недопустимое Q0, возвращено %.1f\n", Q0_DEFAULT);
                q0 = Q0_DEFAULT;
            }
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }

            printf("Введите допуск dQ_max [%.1f..%.1f]: ", DQ_LIMIT_MIN, DQ_LIMIT_MAX);
            if (scanf("%lf", &dq_max) != 1 || dq_max < DQ_LIMIT_MIN || dq_max > DQ_LIMIT_MAX) {
                fprintf(stderr, "Ошибка: недопустимое dQ_max, возвращено %.1f\n", DQ_DEFAULT);
                dq_max = DQ_DEFAULT;
            }
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }

            printf("Введите лимит измерений N [%d..%d]: ", N_LIMIT_MIN, N_LIMIT_MAX);
            if (scanf("%d", &max_measures) != 1 || max_measures < N_LIMIT_MIN || max_measures > N_LIMIT_MAX) {
                fprintf(stderr, "Ошибка: недопустимое N, возвращено %d\n", N_DEFAULT);
                max_measures = N_DEFAULT;
            }
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }
        else if (menu_choice == 3) {
            printf("Режим вывода (1 - все измерения, 2 - только предупреждения и тревоги): ");
            if (scanf("%d", &raw_mode) != 1 || (raw_mode != VIEW_ALL && raw_mode != VIEW_DEVIATIONS)) {
                fprintf(stderr, "Ошибка: неверный режим, установлен режим 1.\n");
                view_mode = VIEW_ALL;
            }
            else {
                view_mode = (ViewMode)raw_mode;
            }
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }
        else if (menu_choice == 4) {
            stream_res = process_stream(input_path, q0, dq_max, max_measures, view_mode);
            if (stream_res.status == 0) {
                printf("--------------------------------------------------------------------------\n");
                printf("[ПРОГРАММА: КОНЕЦ (ОСТАНОВ)]\n");
                printf("Достигнут конец обработки. Успешно: %d | Ошибок в записях: %d\n",
                    stream_res.valid, stream_res.errors);
                printf("Полный отчет сохранен в файл '%s'.\n", OUTPUT_FILE);
            }
        }
        else if (menu_choice == 0) {
            printf("Завершение работы программы.\n");
        }
        else {
            fprintf(stderr, "Неизвестный пункт меню. Выберите от 0 до 4.\n");
        }
    }

    return 0;
}
