#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_LINE_LEN 256
#define MAX_NAME_LEN 64
#define MAX_GENDER_LEN 8
#define NUM_QUERIES 500
#define REPEATS 2000

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender[MAX_GENDER_LEN];
    int korean;
    int english;
    int math;
    int total;
} Student;

typedef struct {
    int max_total;
    int start_idx;
    int end_idx;
} IndexEntry;

/* 전역 숫자 비교 횟수 카운터 */
static long long g_compare_count = 0;

/* 두 정수(총점) 비교 연산 1회를 1회로 측정 */
static inline int compare_total(int a, int b) {
    g_compare_count++;
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

/* 고정밀 실행시간 측정 함수 (나노초 단위 반환) */
double get_time_ns(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int initialized = 0;
    if (!initialized) {
        QueryPerformanceFrequency(&freq);
        initialized = 1;
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1e9 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
#endif
}

/* CSV 파일에서 학생 데이터를 읽고 총점 계산 */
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

    /* 첫 줄 헤더 건너뛰기 */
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

/* 총점 기준 오름차순 정렬 비교 함수 (동점 시 학번 오름차순) */
int cmp_student_total(const void *a, const void *b) {
    const Student *s1 = (const Student *)a;
    const Student *s2 = (const Student *)b;
    if (s1->total != s2->total) {
        return (s1->total < s2->total) ? -1 : 1;
    }
    return (s1->id < s2->id) ? -1 : (s1->id > s2->id);
}

/* [1] 이진 탐색: 동일한 총점을 가진 학생 모두 검색 */
int binary_search_total(const Student *arr, int n, int target, int *out_start, int *out_end) {
    int low = 0;
    int high = n - 1;
    int found_idx = -1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        int cmp = compare_total(arr[mid].total, target);
        if (cmp == 0) {
            found_idx = mid;
            break;
        } else if (cmp < 0) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }

    if (found_idx == -1) {
        *out_start = -1;
        *out_end = -1;
        return 0;
    }

    /* 중복 총점을 가진 좌우 인접 학생 모두 탐색 */
    int start = found_idx;
    while (start - 1 >= 0 && compare_total(arr[start - 1].total, target) == 0) {
        start--;
    }

    int end = found_idx;
    while (end + 1 < n && compare_total(arr[end + 1].total, target) == 0) {
        end++;
    }

    *out_start = start;
    *out_end = end;
    return end - start + 1;
}

/* [2] 보간 탐색: 동일한 총점을 가진 학생 모두 검색 */
int interpolation_search_total(const Student *arr, int n, int target, int *out_start, int *out_end) {
    int low = 0;
    int high = n - 1;
    int found_idx = -1;

    while (low <= high) {
        int low_val = arr[low].total;
        int high_val = arr[high].total;

        if (compare_total(target, low_val) < 0 || compare_total(target, high_val) > 0) {
            break;
        }

        if (low_val == high_val) {
            found_idx = low;
            break;
        }

        long long numerator = (long long)(target - low_val) * (high - low);
        int pos = low + (int)(numerator / (high_val - low_val));
        if (pos < low) pos = low;
        if (pos > high) pos = high;

        int cmp = compare_total(arr[pos].total, target);
        if (cmp == 0) {
            found_idx = pos;
            break;
        } else if (cmp < 0) {
            low = pos + 1;
        } else {
            high = pos - 1;
        }
    }

    if (found_idx == -1) {
        *out_start = -1;
        *out_end = -1;
        return 0;
    }

    /* 중복 총점을 가진 좌우 인접 학생 모두 탐색 */
    int start = found_idx;
    while (start - 1 >= 0 && compare_total(arr[start - 1].total, target) == 0) {
        start--;
    }

    int end = found_idx;
    while (end + 1 < n && compare_total(arr[end + 1].total, target) == 0) {
        end++;
    }

    *out_start = start;
    *out_end = end;
    return end - start + 1;
}

/* 색인표 생성 (m개의 연속 구간 분할, 생성 비용을 검색 비용과 구분하여 측정) */
IndexEntry *build_index_table(const Student *arr, int n, int m, double *out_build_time_us) {
    double t0 = get_time_ns();

    IndexEntry *table = (IndexEntry *)malloc(sizeof(IndexEntry) * m);
    if (!table) return NULL;

    int base_size = n / m;
    int remainder = n % m;
    int current = 0;

    for (int b = 0; b < m; b++) {
        int block_size = base_size + (b < remainder ? 1 : 0);
        int start = current;
        int end = current + block_size - 1;

        table[b].start_idx = start;
        table[b].end_idx = end;
        table[b].max_total = arr[end].total;
        current = end + 1;
    }

    double t1 = get_time_ns();
    *out_build_time_us = (t1 - t0) / 1000.0;
    return table;
}

/* [3] 색인 검색: 색인표 순차 탐색 -> 구간 내부 순차 탐색 (중복 총점 모두 처리) */
int indexed_search_total(const Student *arr, int n, const IndexEntry *table, int m,
                         int target, int *out_start, int *out_end,
                         long long *out_index_cmp, long long *out_block_cmp) {
    long long before_idx = g_compare_count;
    int block = -1;

    /* 1단계: 색인표 순차 탐색 */
    for (int b = 0; b < m; b++) {
        if (compare_total(target, table[b].max_total) <= 0) {
            block = b;
            break;
        }
    }
    *out_index_cmp += (g_compare_count - before_idx);

    if (block == -1) {
        *out_start = -1;
        *out_end = -1;
        return 0;
    }

    /* 2단계: 해당 구간 내부 순차 탐색 */
    long long before_blk = g_compare_count;
    int start = -1;
    int end = -1;

    for (int i = table[block].start_idx; i <= table[block].end_idx; i++) {
        int cmp = compare_total(arr[i].total, target);
        if (cmp == 0) {
            if (start == -1) start = i;
            end = i;
        } else if (cmp > 0) {
            break;
        }
    }

    /* 중복 총점이 다음 구간 경계까지 이어진 경우 연속 확인 */
    if (start != -1 && end == table[block].end_idx) {
        int i = end + 1;
        while (i < n && compare_total(arr[i].total, target) == 0) {
            end = i;
            i++;
        }
    }

    *out_block_cmp += (g_compare_count - before_blk);
    *out_start = start;
    *out_end = end;
    return (start == -1) ? 0 : (end - start + 1);
}

/* 검색 키 생성: 존재하는 총점(80%) + 존재하지 않는 총점(20%) */
void generate_search_keys(const Student *sorted_arr, int n, int *keys, int num_keys) {
    srand(42);
    int missing_candidates[] = {0, 1, 2, 3, 4, 6, 10, 292, 294, 296, 297, 298, 299, 300};
    int num_missing = sizeof(missing_candidates) / sizeof(missing_candidates[0]);

    for (int i = 0; i < num_keys; i++) {
        if (i % 5 == 4) {
            keys[i] = missing_candidates[i % num_missing];
        } else {
            int idx = rand() % n;
            keys[i] = sorted_arr[idx].total;
        }
    }
}

int main(void) {
    const char *filename = "dataset_id_ascending (1).csv";
    int n = 0;

    /* 1. 데이터 로드 및 총점 기준 오름차순 정렬 */
    Student *students = load_students(filename, &n);
    if (!students || n == 0) {
        fprintf(stderr, "학생 데이터를 불러올 수 없습니다.\n");
        return 1;
    }
    qsort(students, n, sizeof(Student), cmp_student_total);

    /* 검색 키 배열 생성 (500개: 성공 400개 + 실패 100개) */
    int search_keys[NUM_QUERIES];
    generate_search_keys(students, n, search_keys, NUM_QUERIES);

    long long total_searches = (long long)NUM_QUERIES * REPEATS;
    volatile int sink = 0;

    /* =========================================================
     * [Experiment 1] Binary Search vs Interpolation Search
     * ========================================================= */
    g_compare_count = 0;
    double t_start = get_time_ns();
    for (int r = 0; r < REPEATS; r++) {
        for (int i = 0; i < NUM_QUERIES; i++) {
            int s, e;
            sink += binary_search_total(students, n, search_keys[i], &s, &e);
        }
    }
    double t_end = get_time_ns();
    double bin_avg_cmp = (double)g_compare_count / total_searches;
    double bin_avg_time_us = (t_end - t_start) / 1000.0 / total_searches;

    g_compare_count = 0;
    t_start = get_time_ns();
    for (int r = 0; r < REPEATS; r++) {
        for (int i = 0; i < NUM_QUERIES; i++) {
            int s, e;
            sink += interpolation_search_total(students, n, search_keys[i], &s, &e);
        }
    }
    t_end = get_time_ns();
    double interp_avg_cmp = (double)g_compare_count / total_searches;
    double interp_avg_time_us = (t_end - t_start) / 1000.0 / total_searches;

    printf("[Experiment 1]\n");
    printf("%-22s %-18s %-18s\n", "Method", "Avg.Comparisons", "Avg.Time (us)");
    printf("--------------------------------------------------------\n");
    printf("%-22s %-18.2f %-18.4f\n", "Binary Search", bin_avg_cmp, bin_avg_time_us);
    printf("%-22s %-18.2f %-18.4f\n\n", "Interpolation Search", interp_avg_cmp, interp_avg_time_us);

    /* =========================================================
     * [Experiment 2] Indexed Search by Index Table Size m
     * ========================================================= */
    int m_values[] = {5, 10, 20, 50, 100, 150, 200, 250, 300, 500, 1000};
    int num_m = sizeof(m_values) / sizeof(m_values[0]);

    int best_m = m_values[0];
    double best_avg_cmp = 1e18;
    double best_avg_time = 1e18;

    printf("[Experiment 2]\n");
    printf("%-16s %-18s %-18s %-14s %-14s %-16s\n",
           "Index Size (m)", "Avg.Comparisons", "Avg.Time (us)",
           "Index Cmp", "Block Cmp", "Build Time (us)");
    printf("------------------------------------------------------------------------------------------------\n");

    for (int k = 0; k < num_m; k++) {
        int m = m_values[k];
        double build_time_us = 0.0;
        IndexEntry *index_table = build_index_table(students, n, m, &build_time_us);
        if (!index_table) continue;

        g_compare_count = 0;
        long long idx_cmp_sum = 0;
        long long blk_cmp_sum = 0;

        t_start = get_time_ns();
        for (int r = 0; r < REPEATS; r++) {
            for (int i = 0; i < NUM_QUERIES; i++) {
                int s, e;
                sink += indexed_search_total(students, n, index_table, m, search_keys[i],
                                             &s, &e, &idx_cmp_sum, &blk_cmp_sum);
            }
        }
        t_end = get_time_ns();

        double avg_cmp = (double)g_compare_count / total_searches;
        double avg_time_us = (t_end - t_start) / 1000.0 / total_searches;
        double avg_idx_cmp = (double)idx_cmp_sum / total_searches;
        double avg_blk_cmp = (double)blk_cmp_sum / total_searches;

        printf("%-16d %-18.2f %-18.4f %-14.2f %-14.2f %-16.2f\n",
               m, avg_cmp, avg_time_us, avg_idx_cmp, avg_blk_cmp, build_time_us);

        if (avg_cmp < best_avg_cmp || (avg_cmp == best_avg_cmp && avg_time_us < best_avg_time)) {
            best_avg_cmp = avg_cmp;
            best_avg_time = avg_time_us;
            best_m = m;
        }

        free(index_table);
    }

    printf("\nBest Index Size : %d\n", best_m);

    (void)sink;
    free(students);
    return 0;
}
