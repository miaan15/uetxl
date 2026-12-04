# UETXL - UET XẾP LỊCH 🐧

## Functions

### Core

```c
static void         uetxl_init(UETXL_Desc desc);
static void         uetxl_destroy(void);
static void         uetxl_solve(void);
static Timetable    uetxl_get_timetable(void);
```

### Add/Get/Setup

```c
static i32          uetxl_add_room(RoomDef room_def);
static i32          uetxl_add_teacher(TeacherDef teacher_def);
static i32          uetxl_add_course(CourseDef course_def);
static i32          uetxl_add_cohort(CohortDef cohort_def);
```

```c
static RoomDef      uetxl_get_room(i32 idx);
static TeacherDef   uetxl_get_teacher(i32 idx);
static CourseDef    uetxl_get_course(i32 idx);
static CohortDef    uetxl_get_cohort(i32 idx);
```

```c
static void         uetxl_set_cohort_course_list(i32 idx, i32 *course_list_buf);
static void         uetxl_set_important_period(i32 period);
```

### Helpers

```c
static i32          uetxl_get_day_from_period(i32 period_idx);
static i32          uetxl_get_period_idx_in_day(i32 period_idx);
static i32          uetxl_get_period(i32 day, i32 period_idx_in_day);

static void         uetxl_set_desc_with_default_penalty(UETXL_Desc *desc);
static void         uetxl_set_desc_with_default_solver(UETXL_Desc *desc);
static void         uetxl_set_desc_with_default_params(UETXL_Desc *desc);
```

## Enums

```c
enum {
    ROOM_TYPE_NORMAL    = 1 << 0,
    ROOM_TYPE_LAB       = 1 << 1,
    ROOM_TYPE_FIELD     = 1 << 2,
};
```

```c
enum {
    COURSE_FLAG_NORMAL      = 1 << 0,
    COURSE_FLAG_ELECTIVE    = 1 << 1,
    COURSE_FLAG_IMPORTANT   = 1 << 2,
};
```

## Structs

```c
struct UETXL_Desc {
    i32     room_num;
    i32     teacher_num;
    i32     course_num;
    i32     cohort_num;

    i32     period_per_day;
    i32     day_num;

    u64     penalty_teacher_on_same_period;
    u64     penalty_teacher_on_unavailable;
    u64     penalty_teacher_over_max_daily;
    u64     penalty_room_on_same_period;
    u64     penalty_room_on_unavailable;
    u64     penalty_room_over_capacity;
    u64     penalty_course_at_wrong_room;
    u64     penalty_course_on_unavailable;
    u64     penalty_cohort_courses_on_same_period;

    u64     penalty_important_course_out_important_period;
    u64     penalty_normal_course_out_important_period;
    u64     penalty_elective_in_important_period;

    u64     penalty_cohort_large_idle_gap_in_day;
    u64     penalty_cohort_large_continuous_period_in_day;
    u64     penalty_teacher_large_idle_gap_in_day;
    u64     penalty_teacher_large_continuous_period_in_day;

    i32     solver_max_iter_num;
    i32     solver_tabu_tenure;
    u64     solver_seed;
    i32     solver_large_gap_period_num;
    i32     solver_large_continuous_period_num;
};
```

### Entities

```c
struct RoomDef {
    i64         id;
    char        name[64];

    ROOM_TYPE   type;
    i32         student_cap;
    u64         unavailable_period_mask;
};
```

```c
struct TeacherDef {
    i64     id;
    char    name[64];

    i32     max_period_per_day; // if <= 0 -> no period cap
    u64     unavailable_period_mask;
};
```

```c
struct CourseDef {
    i64     id;
    char    name[64];
    i32     lecture_idx;

    i32     teacher_idx;
    u64     required_room_mask;
    u64     unavailable_period_mask;
    u64     flags;
    i32     student_num;

    // do not set these during initialization
    i32     cohort_idx;
};
```

```c
struct CohortDef {
    i64     id;
    char    name[64];

    i32     course_num;
    i32     student_num;

    // do not set these during initialization
    i32     *course_list;
};
```

### Timetable

```c
struct TimetableEntry {
    i32     course_idx;
    i32     room_idx;
    i32     period;
};
```

```c
struct Timetable {
    TimetableEntry  *list;
    i32             len;
};
```

