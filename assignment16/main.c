#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LEN 256
#define MAX_NAME_LEN 64
#define MAX_GENDER_LEN 8
#define MAX_K 1000

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender[MAX_GENDER_LEN];
    int korean;
    int english;
    int math;
    int total;
} Student;

/* 전역 이름 비교 횟수 카운터 */
static long long g_compare_count = 0;

/* 두 학생 이름(또는 검색 이름과 학생 이름) 비교 연산 1회를 1회로 카운트 */
int compare_names(const char *name1, const char *name2) {
    g_compare_count++;
    return strcmp(name1, name2);
}

/* CSV 파일에서 학생 데이터를 읽어 동적 배열에 저장 */
Student *load_students(const char *filename, int *out_count) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("Failed to open CSV file");
        return NULL;
    }

    char line[MAX_LINE_LEN];
    int capacity = 1024;
    int count = 0;
    Student *arr = (Student *)malloc(sizeof(Student) * capacity);
    if (!arr) {
        perror("Memory allocation failed");
        fclose(fp);
        return NULL;
    }

    /* 헤더 행 건너뛰기 */
    if (!fgets(line, sizeof(line), fp)) {
        free(arr);
        fclose(fp);
        return NULL;
    }

    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strlen(line) == 0) continue;

        if (count >= capacity) {
            capacity *= 2;
            Student *temp = (Student *)realloc(arr, sizeof(Student) * capacity);
            if (!temp) {
                perror("Memory reallocation failed");
                free(arr);
                fclose(fp);
                return NULL;
            }
            arr = temp;
        }

        char *token = strtok(line, ",");
        if (!token) continue;
        arr[count].id = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        strncpy(arr[count].name, token, MAX_NAME_LEN - 1);
        arr[count].name[MAX_NAME_LEN - 1] = '\0';

        token = strtok(NULL, ",");
        if (!token) continue;
        strncpy(arr[count].gender, token, MAX_GENDER_LEN - 1);
        arr[count].gender[MAX_GENDER_LEN - 1] = '\0';

        token = strtok(NULL, ",");
        if (!token) continue;
        arr[count].korean = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        arr[count].english = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        arr[count].math = atoi(token);

        arr[count].total = arr[count].korean + arr[count].english + arr[count].math;
        count++;
    }

    fclose(fp);
    *out_count = count;
    return arr;
}

/* 학생 성적 및 총점 출력 */
void print_student(const Student *s) {
    printf("ID      : %d\n", s->id);
    printf("Name    : %s\n", s->name);
    printf("Korean  : %d\n", s->korean);
    printf("English : %d\n", s->english);
    printf("Math    : %d\n", s->math);
    printf("Total   : %d\n", s->total);
    printf("--------------------------------------\n");
}

/* [1] 순차 탐색: 정렬되지 않은 원본 배열 전체를 순회하며 동명이인 모두 탐색 */
int sequential_search(const Student *arr, int n, const char *target, int print_flag) {
    int found_count = 0;
    for (int i = 0; i < n; i++) {
        if (compare_names(arr[i].name, target) == 0) {
            found_count++;
            if (print_flag) {
                print_student(&arr[i]);
            }
        }
    }
    if (print_flag && found_count == 0) {
        printf("Name    : %s (Not Found)\n", target);
        printf("--------------------------------------\n");
    }
    return found_count;
}

/* 퀵 정렬: 이름 기준 오름차순 정렬 (Hoare 분할 방식) */
void quick_sort(Student *arr, int left, int right) {
    if (left >= right) return;

    int i = left;
    int j = right;
    char pivot[MAX_NAME_LEN];
    strcpy(pivot, arr[(left + right) / 2].name);

    while (i <= j) {
        while (compare_names(arr[i].name, pivot) < 0) {
            i++;
        }
        while (compare_names(arr[j].name, pivot) > 0) {
            j--;
        }
        if (i <= j) {
            Student temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
            i++;
            j--;
        }
    }

    if (left < j) quick_sort(arr, left, j);
    if (i < right) quick_sort(arr, i, right);
}

/* [2] 이진 탐색: 정렬된 배열에서 이진 탐색 후 인접한 동명이인까지 모두 확인 */
int binary_search(const Student *arr, int n, const char *target, int print_flag) {
    int left = 0;
    int right = n - 1;
    int found_idx = -1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        int cmp = compare_names(arr[mid].name, target);
        if (cmp == 0) {
            found_idx = mid;
            break;
        } else if (cmp < 0) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    if (found_idx == -1) {
        if (print_flag) {
            printf("Name    : %s (Not Found)\n", target);
            printf("--------------------------------------\n");
        }
        return 0;
    }

    /* 동명이인 처리를 위해 좌우 인접 원소 추가 확인 (비교 횟수에 포함) */
    int start = found_idx;
    while (start - 1 >= 0 && compare_names(arr[start - 1].name, target) == 0) {
        start--;
    }

    int end = found_idx;
    while (end + 1 < n && compare_names(arr[end + 1].name, target) == 0) {
        end++;
    }

    int found_count = end - start + 1;
    if (print_flag) {
        for (int idx = start; idx <= end; idx++) {
            print_student(&arr[idx]);
        }
    }
    return found_count;
}

/* 검색 목록 생성: 존재하는 이름(80%)과 존재하지 않는 이름(20%) 혼합 */
void generate_search_queries(const Student *orig, int n, char queries[][MAX_NAME_LEN], int max_k) {
    srand(42);
    for (int i = 0; i < max_k; i++) {
        if (i % 5 == 4) {
            snprintf(queries[i], MAX_NAME_LEN, "NonExistent_%d", i + 1);
        } else {
            int rand_idx = rand() % n;
            strcpy(queries[i], orig[rand_idx].name);
        }
    }
}

int main(void) {
    const char *filename = "dataset_id_ascending (1).csv";
    int n = 0;

    /* 1. CSV 데이터 로드 */
    Student *students = load_students(filename, &n);
    if (!students || n == 0) {
        fprintf(stderr, "학생 데이터를 불러올 수 없습니다.\n");
        return 1;
    }

    /* 원본 배열 복사 후 퀵 정렬 수행 및 최초 정렬 비교 횟수 측정 */
    Student *sorted_students = (Student *)malloc(sizeof(Student) * n);
    if (!sorted_students) {
        perror("Memory allocation failed");
        free(students);
        return 1;
    }
    memcpy(sorted_students, students, sizeof(Student) * n);

    g_compare_count = 0;
    quick_sort(sorted_students, 0, n - 1);
    long long quick_sort_comparisons = g_compare_count;

    /* 2. 학생 이름 검색 및 출력 (엔터만 입력 시 기본 예시 "Liam" 검색) */
    char target_name[MAX_NAME_LEN] = "Liam";
    printf("Enter student name to search (press Enter for default 'Liam'): ");
    if (fgets(target_name, sizeof(target_name), stdin) != NULL) {
        target_name[strcspn(target_name, "\r\n")] = '\0';
        if (strlen(target_name) == 0) {
            strcpy(target_name, "Liam");
        }
    } else {
        strcpy(target_name, "Liam");
    }

    printf("\nSearch Result\n");
    printf("--------------------------------------\n");
    binary_search(sorted_students, n, target_name, 1);

    /* 3. 검색 횟수 K에 따른 비교 횟수 측정 실험 */
    char (*queries)[MAX_NAME_LEN] = malloc(sizeof(char[MAX_K][MAX_NAME_LEN]));
    if (!queries) {
        perror("Memory allocation failed");
        free(students);
        free(sorted_students);
        return 1;
    }
    generate_search_queries(students, n, queries, MAX_K);

    int k_values[] = {1, 5, 10, 15, 20, 25, 30, 50, 100, 200, 500, 1000};
    int num_k = sizeof(k_values) / sizeof(k_values[0]);

    printf("\nComparison Results\n\n");
    printf("%-6s %-14s %-14s\n", "K", "Sequential", "Quick + Binary");
    printf("--------------------------------------\n");

    for (int t = 0; t < num_k; t++) {
        int K = k_values[t];

        /* 순차 탐색 K회 총 비교 횟수 */
        g_compare_count = 0;
        for (int i = 0; i < K; i++) {
            sequential_search(students, n, queries[i], 0);
        }
        long long seq_total = g_compare_count;

        /* 이진 탐색 K회 총 비교 횟수 + 최초 퀵 정렬 비교 횟수 */
        g_compare_count = 0;
        for (int i = 0; i < K; i++) {
            binary_search(sorted_students, n, queries[i], 0);
        }
        long long bin_total = quick_sort_comparisons + g_compare_count;

        printf("%-6d %-14lld %-14lld\n", K, seq_total, bin_total);
    }

    free(queries);
    free(sorted_students);
    free(students);
    return 0;
}
