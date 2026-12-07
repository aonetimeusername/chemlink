#ifndef CHEMLINK_TASKS_H
#define CHEMLINK_TASKS_H
#include <stdbool.h>
#include <stddef.h>
#define TASK_FIELDS 6
#define TASK_VALUE 240
typedef enum {
    T_PRODUCTS, T_HALF, T_PLATING, T_INDUSTRY, T_FARADAY, T_OBSERVE,
    T_OXNUM, T_REDOX_ID, T_BALANCE, T_IONIC, T_DISPLACE,
    T_COUNT
} task_id;
typedef struct {
    const char *title;
    int count;
    const char *fields[TASK_FIELDS];
    const char *hints[TASK_FIELDS];
    unsigned optional;
    bool numeric;
} task_info;
extern const task_info tasks[T_COUNT];
bool task_number_valid(const char *value);
bool task_prompt(task_id id, const char values[][TASK_VALUE], char *out, size_t size);
/* 1: exact offline result, 0: model task, -1: unsupported data. ChemLink sends every form to the Mac. */
int task_calculate(task_id id, const char values[][TASK_VALUE], char *out, size_t size);
#endif
