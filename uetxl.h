/*
 * MIT License
 *
 * Copyright (c) 2026 Miaan
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef UETXL_H
#define UETXL_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// MACRO **********************************************************
typedef int8_t      i8;
typedef int16_t     i16;
typedef int32_t     i32;
typedef int64_t     i64;

typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;

typedef float       f32;
typedef double      f64;

typedef size_t      usize;

#define UETXL_MAX_ALIGN 8

// STRUCTS ********************************************************

// Algorithm
typedef struct {
    void    *buf;
    usize   cap;
    usize   offset;
} Arena;

// Enums
typedef enum {
    ROOM_TYPE_NORMAL    = 1 << 0,
    ROOM_TYPE_LAB       = 1 << 1,
    ROOM_TYPE_FIELD     = 1 << 2,
} ROOM_TYPE;

typedef enum {
    COURSE_FLAG_NORMAL      = 1 << 0,
    COURSE_FLAG_ELECTIVE    = 1 << 1,
    COURSE_FLAG_IMPORTANT   = 1 << 2,
} COURSE_FLAG;

// Defs
typedef struct {
    i64         id;
    char        name[64];

    ROOM_TYPE   type;
    i32         student_cap;
    u64         unavailable_period_mask;
} RoomDef;

typedef struct {
    i64     id;
    char    name[64];

    i32     max_period_per_day; // if <= 0 -> no period cap
    u64     unavailable_period_mask;
} TeacherDef;

typedef struct {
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
} CourseDef;

typedef struct {
    i64     id;
    char    name[64];

    i32     course_num;
    i32     student_num;

    // do not set these during initialization
    i32     *course_list;
} CohortDef;

typedef struct {
    i32     course_idx;
    i32     room_idx;
    i32     period;
} TimetableEntry;

typedef struct {
    TimetableEntry  *list;
    i32             len;
} Timetable;

typedef struct {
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
} UETXL_Desc;

// FUNCTION *******************************************************
static void         uetxl_init(UETXL_Desc desc);
static void         uetxl_destroy(void);
static void         uetxl_solve(void);
static Timetable    uetxl_get_timetable(void);

static i32          uetxl_add_room(RoomDef room_def);
static i32          uetxl_add_teacher(TeacherDef teacher_def);
static i32          uetxl_add_course(CourseDef course_def);
static i32          uetxl_add_cohort(CohortDef cohort_def);

static RoomDef      uetxl_get_room(i32 idx);
static TeacherDef   uetxl_get_teacher(i32 idx);
static CourseDef    uetxl_get_course(i32 idx);
static CohortDef    uetxl_get_cohort(i32 idx);

static void         uetxl_set_cohort_course_list(i32 idx, i32 *course_list_buf);

static void         uetxl_set_important_period(i32 period);

// helper
static i32  uetxl_get_day_from_period(i32 period_idx);
static i32  uetxl_get_period_idx_in_day(i32 period_idx);
static i32  uetxl_get_period(i32 day, i32 period_idx_in_day);

static void uetxl_set_desc_with_default_penalty(UETXL_Desc *desc);
static void uetxl_set_desc_with_default_solver(UETXL_Desc *desc);
static void uetxl_set_desc_with_default_params(UETXL_Desc *desc);

// IMPLEMENTATION *************************************************
// #define UETXL_IMPLEMENTATION
#ifdef UETXL_IMPLEMENTATION

// GLOBAL_STATE
static Arena    arena           = {0};

static i32      room_num        = 0;
static i32      teacher_num     = 0;
static i32      course_num      = 0;
static i32      cohort_num      = 0;

static i32      period_per_day  = 0;
static i32      day_num         = 0;
static i32      period_num      = 0;

static u64      penalty_teacher_on_same_period          = 0;
static u64      penalty_teacher_on_unavailable          = 0;
static u64      penalty_teacher_over_max_daily          = 0;
static u64      penalty_room_on_same_period             = 0;
static u64      penalty_room_on_unavailable             = 0;
static u64      penalty_room_over_capacity              = 0;
static u64      penalty_course_at_wrong_room            = 0;
static u64      penalty_course_on_unavailable           = 0;
static u64      penalty_cohort_courses_on_same_period   = 0;

static u64      penalty_important_course_out_important_period   = 0;
static u64      penalty_normal_course_out_important_period      = 0;
static u64      penalty_elective_in_important_period            = 0;

static u64      penalty_cohort_large_idle_gap_in_day            = 0;
static u64      penalty_cohort_large_continuous_period_in_day   = 0;
static u64      penalty_teacher_large_idle_gap_in_day           = 0;
static u64      penalty_teacher_large_continuous_period_in_day  = 0;

static i32      solver_max_iter_num                     = 0;
static i32      solver_tabu_tenure                      = 0;
static i32      solver_large_gap_period_num             = 0;
static i32      solver_large_continuous_period_num      = 0;

static u64      rng_state                               = 0;

static u64      important_period_mask                   = 0;

typedef struct {
    RoomDef     *buf;
    i32         len;
    i32         cap;
} RoomDefList;
static RoomDefList room_def_list = {0};

typedef struct {
    TeacherDef  *buf;
    i32         len;
    i32         cap;
} TeacherDefList;
static TeacherDefList teacher_def_list = {0};

typedef struct {
    CourseDef   *buf;
    i32         len;
    i32         cap;
} CourseDefList;
static CourseDefList course_def_list = {0};

typedef struct {
    i32         *buf;
    i32         cap;
} CohortCourseStore;
static CohortCourseStore cohort_course_store = {0};

typedef struct {
    CohortDef   *buf;
    i32         len;
    i32         cap;
} CohortDefList;
static CohortDefList cohort_def_list = {0};

static Timetable timetable          = {0};
static Timetable solution_timetable = {0};

static i32  *teacher_num_on_period_buf          = NULL;
static i32  *room_num_on_period_buf             = NULL;
static i32  *cohort_courses_num_on_period_buf   = NULL;
static i32  *teacher_period_num_in_day_buf      = NULL;

static u64  *cohort_used_period_in_day_buf      = NULL;
static u64  *teacher_used_period_in_day_buf     = NULL;

static i32  *tabu_until_buf                     = NULL;

static u64  *course_penalty_list                = NULL;
static u64  timetable_penalty                   = 0;
static u64  solution_penalty                    = 0;

#define DECLARE_MATRIX_2D(name, buf, y)         i32 (*name)[y]  = (i32 (*)[y]) (buf)
#define DECLARE_MASK_MATRIX_2D(name, buf, y)    u64 (*name)[y]  = (u64 (*)[y]) (buf)

// ALGORITHM ******************************************************
static usize align_up(usize offset,
                      usize align) {
    usize mod = offset & (align - 1);
    if (mod != 0) {
        offset += (align - mod);
    }

    return offset;
}

static void arena_init(Arena *a,
                       usize cap) {
    a->buf = malloc(cap);
    memset(a->buf, 0, cap);

    a->cap      = cap;
    a->offset   = 0;
}

static void arena_destroy(Arena *a) {
    free(a->buf);
    a->buf      = NULL;
    a->cap      = 0;
    a->offset   = 0;
}

static void *arena_alloc_aligned(Arena *a,
                                 usize size,
                                 usize align) {
    usize offset = align_up(a->offset, align);

    assert(size != 0);
    assert(align != 0 && (align & (align - 1)) == 0);

    if (offset + size > a->cap) {
        assert(false);
        return NULL;
    }

    a->offset = offset + size;

    return (void *)((char *)a->buf + offset);
}

static void *arena_alloc(Arena *a,
                         usize size) {
    return arena_alloc_aligned(a, size, UETXL_MAX_ALIGN);
}

static void mask_set(u64 *mask, i32 p, bool v) {
    assert(p >= 0 && p < 64);
    *mask = (*mask & ~(1ULL << p)) | ((u64)v << p);
}

static bool mask_get(u64 mask, i32 p) {
    assert(p >= 0 && p < 64);
    return ((mask >> p) & 1ULL) != 0;
}

static i32 mask_get_first_bit(u64 mask) {
    assert(mask != 0);
    return __builtin_ctzll(mask);
}

static i32 mask_get_last_bit(u64 mask) {
    assert(mask != 0);
    return 63 - __builtin_clzll(mask);
}

static u64 rng_next(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

// DEFINITIONS ****************************************************
static i32 uetxl_add_room(RoomDef room_def) {
    assert(room_def_list.len < room_def_list.cap);
    assert(room_def.type != 0);

    i32 idx                     = room_def_list.len++;
    room_def_list.buf[idx]      = room_def;

    return idx;
}

static i32 uetxl_add_teacher(TeacherDef teacher_def) {
    assert(teacher_def_list.len < teacher_def_list.cap);

    i32 idx                     = teacher_def_list.len++;
    teacher_def_list.buf[idx]   = teacher_def;

    if (teacher_def.max_period_per_day <= 0) {
        teacher_def_list.buf[idx].max_period_per_day    = period_per_day;
    }

    return idx;
}

static i32 uetxl_add_course(CourseDef course_def) {
    assert(course_def_list.len < course_def_list.cap);

    course_def.cohort_idx       = -1;
    i32 idx                     = course_def_list.len++;
    course_def_list.buf[idx]    = course_def;

    return idx;
}

static i32 uetxl_add_cohort(CohortDef cohort_def) {
    assert(cohort_def_list.len < cohort_def_list.cap);
    assert(cohort_def.course_num <= course_def_list.cap);
    assert(cohort_def.course_num > 0);

    i32 idx                 = cohort_def_list.len;
    CohortDef *cohort       = &cohort_def_list.buf[idx];

    *cohort                 = cohort_def;
    cohort->course_list     = &cohort_course_store.buf[idx * course_def_list.cap];

    cohort_def_list.len++;

    return idx;
}

static RoomDef uetxl_get_room(i32 idx) {
    assert(idx >= 0 && idx < room_def_list.len);
    return room_def_list.buf[idx];
}

static TeacherDef uetxl_get_teacher(i32 idx) {
    assert(idx >= 0 && idx < teacher_def_list.len);
    return teacher_def_list.buf[idx];
}

static CourseDef uetxl_get_course(i32 idx) {
    assert(idx >= 0 && idx < course_def_list.len);
    return course_def_list.buf[idx];
}

static CohortDef uetxl_get_cohort(i32 idx) {
    assert(idx >= 0 && idx < cohort_def_list.len);
    return cohort_def_list.buf[idx];
}

static void uetxl_set_cohort_course_list(i32 idx, i32 *course_list_buf) {
    assert(course_list_buf != NULL);

    CohortDef cohort_def = cohort_def_list.buf[idx];
    assert(cohort_def.course_num <= course_def_list.cap);
    assert(cohort_def.course_num > 0);

    memcpy(cohort_def.course_list,
           course_list_buf,
           cohort_def.course_num * sizeof(i32));

    for (i32 i = 0; i < cohort_def.course_num; i++) {
        course_def_list.buf[course_list_buf[i]].cohort_idx = idx;
    }
}

static void uetxl_set_important_period(i32 period) {
    assert(period >= 0 && period < period_num);
    mask_set(&important_period_mask, period, 1);
}

// UETXL **********************************************************
static void uetxl_init(UETXL_Desc desc) {
    room_num        = desc.room_num;
    teacher_num     = desc.teacher_num;
    course_num      = desc.course_num;
    cohort_num      = desc.cohort_num;

    period_per_day  = desc.period_per_day;
    day_num         = desc.day_num;
    period_num      = desc.period_per_day * desc.day_num;
    assert(period_num <= 64);

    penalty_teacher_on_same_period        = desc.penalty_teacher_on_same_period;
    penalty_teacher_on_unavailable        = desc.penalty_teacher_on_unavailable;
    penalty_teacher_over_max_daily        = desc.penalty_teacher_over_max_daily;
    penalty_room_on_same_period           = desc.penalty_room_on_same_period;
    penalty_room_on_unavailable           = desc.penalty_room_on_unavailable;
    penalty_room_over_capacity            = desc.penalty_room_over_capacity;
    penalty_course_at_wrong_room          = desc.penalty_course_at_wrong_room;
    penalty_course_on_unavailable         = desc.penalty_course_on_unavailable;
    penalty_cohort_courses_on_same_period = desc.penalty_cohort_courses_on_same_period;

    assert(desc.solver_large_gap_period_num > 0 && desc.solver_large_gap_period_num <= period_per_day);
    assert(desc.solver_large_continuous_period_num > 0 && desc.solver_large_continuous_period_num <= period_per_day);

    penalty_cohort_large_idle_gap_in_day            = desc.penalty_cohort_large_idle_gap_in_day;
    penalty_cohort_large_continuous_period_in_day   = desc.penalty_cohort_large_continuous_period_in_day;
    penalty_teacher_large_idle_gap_in_day           = desc.penalty_teacher_large_idle_gap_in_day;
    penalty_teacher_large_continuous_period_in_day  = desc.penalty_teacher_large_continuous_period_in_day;

    penalty_important_course_out_important_period   = desc.penalty_important_course_out_important_period;
    penalty_normal_course_out_important_period      = desc.penalty_normal_course_out_important_period;
    penalty_elective_in_important_period            = desc.penalty_elective_in_important_period;

    solver_max_iter_num                 = desc.solver_max_iter_num;
    solver_tabu_tenure                  = desc.solver_tabu_tenure;
    solver_large_gap_period_num         = desc.solver_large_gap_period_num;
    solver_large_continuous_period_num  = desc.solver_large_continuous_period_num;

    rng_state               = desc.solver_seed > 0 ? desc.solver_seed : 67;

    important_period_mask   = 0;

    usize room_def_list_size            = room_num * sizeof(RoomDef);
    usize teacher_def_list_size         = teacher_num * sizeof(TeacherDef);
    usize course_def_list_size          = course_num * sizeof(CourseDef);
    usize cohort_course_idx_store_size  = cohort_num * course_num * sizeof(i32);
    usize cohort_def_list_size          = cohort_num * sizeof(CohortDef);
    usize timetable_size                = course_num * sizeof(TimetableEntry);

    usize teacher_num_on_period_size        = teacher_num * period_num * sizeof(i32);
    usize room_num_on_period_size           = room_num * period_num * sizeof(i32);
    usize cohort_courses_num_on_period_size = cohort_num * period_num * sizeof(i32);
    usize teacher_period_num_in_day_size    = teacher_num * day_num * sizeof(i32);

    usize cohort_used_period_in_day_size    = cohort_num * day_num * sizeof(u64);
    usize teacher_used_period_in_day_size   = teacher_num * day_num * sizeof(u64);

    usize tabu_until_size                   = course_num * period_num * sizeof(i32);

    usize course_penalty_list_size          = course_num * sizeof(u64);

    // Allocate all the memory needed for the entire system
    usize total_size = 0;

    // room def
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += room_def_list_size;

    // teacher def
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += teacher_def_list_size;

    // course def
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += course_def_list_size;

    // cohort course idx store
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += cohort_course_idx_store_size;

    // cohort def
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += cohort_def_list_size;

    // timetable
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += timetable_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += timetable_size;

    // more solve buffers
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += teacher_num_on_period_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += room_num_on_period_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += cohort_courses_num_on_period_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += teacher_period_num_in_day_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += cohort_used_period_in_day_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += teacher_used_period_in_day_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += tabu_until_size;

    total_size  = align_up(total_size, UETXL_MAX_ALIGN);
    total_size += course_penalty_list_size;

    //
    total_size  = align_up(total_size, UETXL_MAX_ALIGN);

    arena_init(&arena, total_size);

    // Systems
    room_def_list.buf       = (RoomDef *)arena_alloc(&arena, room_def_list_size);
    room_def_list.len       = 0;
    room_def_list.cap       = room_num;

    teacher_def_list.buf    = (TeacherDef *)arena_alloc(&arena, teacher_def_list_size);
    teacher_def_list.len    = 0;
    teacher_def_list.cap    = teacher_num;

    cohort_course_store.buf = (i32 *)arena_alloc(&arena, cohort_course_idx_store_size);
    cohort_course_store.cap = cohort_num * course_num;

    course_def_list.buf     = (CourseDef *)arena_alloc(&arena, course_def_list_size);
    course_def_list.len     = 0;
    course_def_list.cap     = course_num;

    cohort_def_list.buf     = (CohortDef *)arena_alloc(&arena, cohort_def_list_size);
    cohort_def_list.len     = 0;
    cohort_def_list.cap     = cohort_num;

    timetable.list          = (TimetableEntry *)arena_alloc(&arena, timetable_size);
    timetable.len           = course_num;

    solution_timetable.list = (TimetableEntry *)arena_alloc(&arena, timetable_size);
    solution_timetable.len  = course_num;

    // solve buffers
    teacher_num_on_period_buf        = (i32 *)arena_alloc(&arena,
                                                         teacher_num_on_period_size);
    room_num_on_period_buf           = (i32 *)arena_alloc(&arena,
                                                         room_num_on_period_size);
    cohort_courses_num_on_period_buf = (i32 *)arena_alloc(&arena,
                                                         cohort_courses_num_on_period_size);
    teacher_period_num_in_day_buf    = (i32 *)arena_alloc(&arena,
                                                         teacher_period_num_in_day_size);

    cohort_used_period_in_day_buf    = (u64 *)arena_alloc(&arena,
                                                         cohort_used_period_in_day_size);
    teacher_used_period_in_day_buf   = (u64 *)arena_alloc(&arena,
                                                         teacher_used_period_in_day_size);

    tabu_until_buf                   = (i32 *)arena_alloc(&arena,
                                                         tabu_until_size);

    course_penalty_list              = (u64 *)arena_alloc(&arena,
                                                         course_penalty_list_size);

    printf("UETXL: Total size: %lf KB\n", (f64)total_size / 1024);
}

static void uetxl_destroy(void) {
    arena_destroy(&arena);
}

// PENALTY HELPERS
static u64 penalty_teacher_conflict(TeacherDef teacher,
                                    i32 teacher_count_on_period,
                                    i32 teacher_count_in_day,
                                    i32 period) {
    u64 penalty = 0;

    if (teacher_count_on_period > 1) {
        penalty += penalty_teacher_on_same_period;
    }

    if (mask_get(teacher.unavailable_period_mask, period)) {
        penalty += penalty_teacher_on_unavailable;
    }

    if (teacher_count_in_day > teacher.max_period_per_day) {
        penalty += penalty_teacher_over_max_daily;
    }

    return penalty;
}

static u64 penalty_room_conflict(RoomDef room,
                                 CourseDef course,
                                 i32 room_count_on_period,
                                 i32 period) {
    u64 penalty = 0;

    if (room_count_on_period > 1) {
        penalty += penalty_room_on_same_period;
    }

    if (mask_get(room.unavailable_period_mask, period)) {
        penalty += penalty_room_on_unavailable;
    }

    if (course.student_num > room.student_cap) {
        penalty += penalty_room_over_capacity;
    }

    return penalty;
}

static u64 penalty_course_conflict(CourseDef course,
                                   RoomDef room,
                                   i32 period) {
    u64 penalty = 0;

    if (course.required_room_mask != 0
        && (course.required_room_mask & room.type) == 0) {
        penalty += penalty_course_at_wrong_room;
    }

    if (mask_get(course.unavailable_period_mask, period)) {
        penalty += penalty_course_on_unavailable;
    }

    return penalty;
}

static u64 penalty_cohort_conflict(i32 cohort_count_on_period) {
    if (cohort_count_on_period > 1) {
        return penalty_cohort_courses_on_same_period;
    }

    return 0;
}

static u64 penalty_course_important_period(u64 flags, i32 period) {
    bool is_important_period = mask_get(important_period_mask, period);

    if (!is_important_period) {
        if (flags & COURSE_FLAG_IMPORTANT) {
            return penalty_important_course_out_important_period;
        }
        if (flags & COURSE_FLAG_NORMAL) {
            return penalty_normal_course_out_important_period;
        }
    } else {
        if (flags & COURSE_FLAG_ELECTIVE) {
            return penalty_elective_in_important_period;
        }
    }

    return 0;
}

static u64 penalty_day_mask(u64 day_mask, u64 gap_penalty, u64 continuous_penalty) {
    if (day_mask == 0) {
        return 0;
    }

    u64 penalty = 0;

    i32 first = mask_get_first_bit(day_mask);
    i32 last  = mask_get_last_bit(day_mask);

    // large idle gap
    i32 cur_gap = 0;
    for (i32 p = first + 1; p < last; p++) {
        if (!mask_get(day_mask, p)) {
            cur_gap++;
            if (cur_gap >= solver_large_gap_period_num) {
                penalty += gap_penalty;
                break;
            }
        } else {
            cur_gap = 0;
        }
    }

    // large continuous
    i32 cur_cont = 0;
    for (i32 p = first; p <= last; p++) {
        if (mask_get(day_mask, p)) {
            cur_cont++;
            if (cur_cont >= solver_large_continuous_period_num) {
                penalty += continuous_penalty;
                break;
            }
        } else {
            cur_cont = 0;
        }
    }

    return penalty;
}

static u64 penalty_cohort_day_mask(u64 day_mask) {
    return penalty_day_mask(day_mask,
                            penalty_cohort_large_idle_gap_in_day,
                            penalty_cohort_large_continuous_period_in_day);
}

static u64 penalty_teacher_day_mask(u64 day_mask) {
    return penalty_day_mask(day_mask,
                            penalty_teacher_large_idle_gap_in_day,
                            penalty_teacher_large_continuous_period_in_day);
}

static void handle_cal_timetable_penalty(void) {
    timetable_penalty = 0;

    memset(teacher_num_on_period_buf,           0,  teacher_num * period_num * sizeof(i32));
    memset(room_num_on_period_buf,              0,  room_num * period_num * sizeof(i32));
    memset(cohort_courses_num_on_period_buf,    0,  cohort_num * period_num * sizeof(i32));
    memset(teacher_period_num_in_day_buf,       0,  teacher_num * day_num * sizeof(i32));
    memset(cohort_used_period_in_day_buf,       0,  cohort_num * day_num * sizeof(u64));
    memset(teacher_used_period_in_day_buf,      0,  teacher_num * day_num * sizeof(u64));

    DECLARE_MATRIX_2D(teacher_num_on_period,
                      teacher_num_on_period_buf,
                      period_num);
    DECLARE_MATRIX_2D(room_num_on_period,
                      room_num_on_period_buf,
                      period_num);
    DECLARE_MATRIX_2D(cohort_courses_num_on_period,
                      cohort_courses_num_on_period_buf,
                      period_num);
    DECLARE_MATRIX_2D(teacher_period_num_in_day,
                      teacher_period_num_in_day_buf,
                      day_num);
    DECLARE_MASK_MATRIX_2D(cohort_used_period_in_day,
                           cohort_used_period_in_day_buf,
                           day_num);
    DECLARE_MASK_MATRIX_2D(teacher_used_period_in_day,
                           teacher_used_period_in_day_buf,
                           day_num);

    // cal penalty
    for (i32 i = 0; i < timetable.len; i++) {
        TimetableEntry entry = timetable.list[i];

        i32 course_idx      = entry.course_idx;
        assert(course_idx >= 0 && course_idx < course_num);
        CourseDef course    = uetxl_get_course(course_idx);

        i32 room_idx        = entry.room_idx;
        i32 teacher_idx     = course.teacher_idx;
        i32 cohort_idx      = course.cohort_idx;
        i32 period          = entry.period;
        i32 day             = uetxl_get_day_from_period(period);
        i32 p_in_day        = uetxl_get_period_idx_in_day(period);
        assert(room_idx >= 0    && room_idx < room_num);
        assert(teacher_idx >= 0 && teacher_idx < teacher_num);
        assert(cohort_idx >= 0  && cohort_idx < cohort_num);
        assert(period >= 0      && period < period_num);

        RoomDef room        = uetxl_get_room(room_idx);
        TeacherDef teacher  = uetxl_get_teacher(teacher_idx);

        // set matrixes
        teacher_num_on_period[teacher_idx][period]++;
        teacher_period_num_in_day[teacher_idx][day]++;
        room_num_on_period[room_idx][period]++;
        cohort_courses_num_on_period[cohort_idx][period]++;

        mask_set(&cohort_used_period_in_day[cohort_idx][day], p_in_day, true);
        mask_set(&teacher_used_period_in_day[teacher_idx][day], p_in_day, true);

        u64 course_penalty = 0;

        course_penalty += penalty_teacher_conflict(teacher,
                                                   teacher_num_on_period[teacher_idx][period],
                                                   teacher_period_num_in_day[teacher_idx][day],
                                                   period);
        course_penalty += penalty_room_conflict(room,
                                                course,
                                                room_num_on_period[room_idx][period],
                                                period);
        course_penalty += penalty_course_conflict(course,
                                                  room,
                                                  period);
        course_penalty += penalty_cohort_conflict(cohort_courses_num_on_period[cohort_idx][period]);
        course_penalty += penalty_course_important_period(course.flags, period);

        course_penalty_list[course_idx] = course_penalty; // maybe not use
        timetable_penalty += course_penalty;
    }

    for (i32 cohort_idx = 0; cohort_idx < cohort_num; cohort_idx++) {
        for (i32 day = 0; day < day_num; day++) {
            timetable_penalty += penalty_cohort_day_mask(cohort_used_period_in_day[cohort_idx][day]);
        }
    }

    for (i32 teacher_idx = 0; teacher_idx < teacher_num; teacher_idx++) {
        for (i32 day = 0; day < day_num; day++) {
            timetable_penalty += penalty_teacher_day_mask(teacher_used_period_in_day[teacher_idx][day]);
        }
    }
}

static u64 penalty_cal_if_reassign(i32 c, i32 old_r, i32 old_p, i32 r, i32 p) {
    assert(c >= 0       && c < course_num);
    assert(old_r >= 0   && old_r < room_num);
    assert(old_p >= 0   && old_p < period_num);
    assert(r >= 0       && r < room_num);
    assert(p >= 0       && p < period_num);
    assert(!(r == old_r && p == old_p));

    CourseDef course    = uetxl_get_course(c);
    i32 t               = course.teacher_idx;
    i32 cohort          = course.cohort_idx;
    assert(t >= 0       && t < teacher_num);
    assert(cohort >= 0  && cohort < cohort_num);

    TeacherDef teacher  = uetxl_get_teacher(t);
    RoomDef old_room    = uetxl_get_room(old_r);
    RoomDef room        = uetxl_get_room(r);

    i32 old_d           = uetxl_get_day_from_period(old_p);
    i32 d               = uetxl_get_day_from_period(p);

    DECLARE_MATRIX_2D(teacher_num_on_period,
                      teacher_num_on_period_buf,
                      period_num);
    DECLARE_MATRIX_2D(room_num_on_period,
                      room_num_on_period_buf,
                      period_num);
    DECLARE_MATRIX_2D(cohort_courses_num_on_period,
                      cohort_courses_num_on_period_buf,
                      period_num);
    DECLARE_MATRIX_2D(teacher_period_num_in_day,
                      teacher_period_num_in_day_buf,
                      day_num);
    DECLARE_MASK_MATRIX_2D(cohort_used_period_in_day,
                           cohort_used_period_in_day_buf,
                           day_num);
    DECLARE_MASK_MATRIX_2D(teacher_used_period_in_day,
                           teacher_used_period_in_day_buf,
                           day_num);

    u64 new_penalty = timetable_penalty;

    // remove old state contribution
    i32 old_t_day_count = (d != old_d) ? teacher_period_num_in_day[t][old_d] : 0;
    new_penalty -= penalty_teacher_conflict(teacher,
                                            teacher_num_on_period[t][old_p],
                                            old_t_day_count,
                                            old_p);
    new_penalty -= penalty_room_conflict(old_room,
                                         course,
                                         room_num_on_period[old_r][old_p],
                                         old_p);
    new_penalty -= penalty_course_conflict(course,
                                           old_room,
                                           old_p);
    new_penalty -= penalty_cohort_conflict(cohort_courses_num_on_period[cohort][old_p]);
    new_penalty -= penalty_course_important_period(course.flags, old_p);

    // add new state contribution
    i32 new_t_period_count = (p != old_p) ? teacher_num_on_period[t][p] + 1 : teacher_num_on_period[t][p];
    i32 new_t_day_count    = (d != old_d) ? teacher_period_num_in_day[t][d] + 1 : 0;
    i32 new_r_period_count = room_num_on_period[r][p] + 1;
    i32 new_c_period_count = (p != old_p) ? cohort_courses_num_on_period[cohort][p] + 1 : cohort_courses_num_on_period[cohort][p];

    new_penalty += penalty_teacher_conflict(teacher,
                                            new_t_period_count,
                                            new_t_day_count,
                                            p);
    new_penalty += penalty_room_conflict(room,
                                         course,
                                         new_r_period_count,
                                         p);
    new_penalty += penalty_course_conflict(course,
                                           room,
                                           p);
    new_penalty += penalty_cohort_conflict(new_c_period_count);
    new_penalty += penalty_course_important_period(course.flags, p);

    // day mask idle gap & continuous period
    if (p != old_p) {
        i32 old_p_in_day = uetxl_get_period_idx_in_day(old_p);
        i32 p_in_day     = uetxl_get_period_idx_in_day(p);

        if (old_d == d) {
            u64 old_c_mask = cohort_used_period_in_day[cohort][d];
            u64 new_c_mask = old_c_mask;
            if (cohort_courses_num_on_period[cohort][old_p] == 1) {
                mask_set(&new_c_mask, old_p_in_day, false);
            }
            mask_set(&new_c_mask, p_in_day, true);
            new_penalty -= penalty_cohort_day_mask(old_c_mask);
            new_penalty += penalty_cohort_day_mask(new_c_mask);

            u64 old_t_mask = teacher_used_period_in_day[t][d];
            u64 new_t_mask = old_t_mask;
            if (teacher_num_on_period[t][old_p] == 1) {
                mask_set(&new_t_mask, old_p_in_day, false);
            }
            mask_set(&new_t_mask, p_in_day, true);
            new_penalty -= penalty_teacher_day_mask(old_t_mask);
            new_penalty += penalty_teacher_day_mask(new_t_mask);
        } else {
            u64 old_c_mask_d1 = cohort_used_period_in_day[cohort][old_d];
            u64 new_c_mask_d1 = old_c_mask_d1;
            if (cohort_courses_num_on_period[cohort][old_p] == 1) {
                mask_set(&new_c_mask_d1, old_p_in_day, false);
            }
            u64 old_c_mask_d2 = cohort_used_period_in_day[cohort][d];
            u64 new_c_mask_d2 = old_c_mask_d2;
            mask_set(&new_c_mask_d2, p_in_day, true);

            new_penalty -= penalty_cohort_day_mask(old_c_mask_d1);
            new_penalty += penalty_cohort_day_mask(new_c_mask_d1);
            new_penalty -= penalty_cohort_day_mask(old_c_mask_d2);
            new_penalty += penalty_cohort_day_mask(new_c_mask_d2);

            u64 old_t_mask_d1 = teacher_used_period_in_day[t][old_d];
            u64 new_t_mask_d1 = old_t_mask_d1;
            if (teacher_num_on_period[t][old_p] == 1) {
                mask_set(&new_t_mask_d1, old_p_in_day, false);
            }
            u64 old_t_mask_d2 = teacher_used_period_in_day[t][d];
            u64 new_t_mask_d2 = old_t_mask_d2;
            mask_set(&new_t_mask_d2, p_in_day, true);

            new_penalty -= penalty_teacher_day_mask(old_t_mask_d1);
            new_penalty += penalty_teacher_day_mask(new_t_mask_d1);
            new_penalty -= penalty_teacher_day_mask(old_t_mask_d2);
            new_penalty += penalty_teacher_day_mask(new_t_mask_d2);
        }
    }

    return new_penalty;
}

static void uetxl_solve(void) {
    solution_penalty = UINT64_MAX;

    memset(tabu_until_buf, 0, course_num * period_num * sizeof(i32));
    DECLARE_MATRIX_2D(tabu_until,
                      tabu_until_buf,
                      period_num);

    memset(course_penalty_list, 0, course_num * sizeof(u64));

    // init solution
    timetable.len = course_num;
    for (i32 c = 0; c < course_num; c++) {
        timetable.list[c].course_idx = c;
        rng_next();
        timetable.list[c].room_idx   = rng_state % room_num;
        rng_next();
        timetable.list[c].period     = rng_state % period_num;
    }
    handle_cal_timetable_penalty();

    // tabu search
    for (i32 tabu_iter = 0;
        tabu_iter < solver_max_iter_num && solution_penalty > 0;
        tabu_iter++) {
        u64 best_penalty    = UINT64_MAX;
        i32 best_c          = 0;
        i32 best_r          = 0;
        i32 best_p          = 0;

        i32 changed         = 0;

        // try re-assign a course to a new room/period
        for (i32 c = 0; c < course_num; c++) {
            i32 old_r           = timetable.list[c].room_idx;
            i32 old_p           = timetable.list[c].period;
            for (i32 r = 0; r < room_num; r++) {
                for (i32 p = 0; p < period_num; p++) {
                    if (r == old_r && p == old_p) { continue; }

                    // cal new penalty if re-assign
                    u64 new_penalty = penalty_cal_if_reassign(c, old_r, old_p, r, p);

                    bool is_tabu        = tabu_until[c][p] > tabu_iter;
                    bool is_aspiration  = new_penalty < solution_penalty;

                    if ((!is_tabu || is_aspiration) // if aspiration then it is ok even on tabu
                        && new_penalty < best_penalty) {
                        best_penalty    = new_penalty;
                        best_c          = c;
                        best_r          = r;
                        best_p          = p;

                        changed = 1;
                    }
                }
            }
        }

        if (changed == 0) { continue; }

        i32 old_p = timetable.list[best_c].period;
        tabu_until[best_c][old_p] = tabu_iter + solver_tabu_tenure;

        if (changed == 1) {
            timetable.list[best_c].room_idx = best_r;
            timetable.list[best_c].period = best_p;
        } else {
            assert(false);
        }

        handle_cal_timetable_penalty();

        if (timetable_penalty < solution_penalty) {
            solution_penalty = timetable_penalty;
            memcpy(solution_timetable.list,
                   timetable.list,
                   timetable.len * sizeof(TimetableEntry));
        }

        printf("UETXL: Solution #%3d penalty: %lu\n", tabu_iter, timetable_penalty);
    }

    printf("UETXL: Solution penalty: %lu\n", timetable_penalty);
}

static Timetable uetxl_get_timetable(void) {
    return solution_timetable;
}

// helper
static i32 uetxl_get_day_from_period(i32 period_idx) {
    return period_idx / period_per_day;
}

static i32 uetxl_get_period_idx_in_day(i32 period_idx) {
    return period_idx % period_per_day;
}

static i32 uetxl_get_period(i32 day, i32 period_idx_in_day) {
    return day * period_per_day + period_idx_in_day;
}

static void uetxl_set_desc_with_default_penalty(UETXL_Desc *desc) {
    desc->penalty_teacher_on_same_period        = 1e9;
    desc->penalty_teacher_on_unavailable        = 1e9;
    desc->penalty_teacher_over_max_daily        = 1e9;
    desc->penalty_room_on_same_period           = 1e9;
    desc->penalty_room_on_unavailable           = 1e9;
    desc->penalty_room_over_capacity            = 1e9;
    desc->penalty_course_at_wrong_room          = 1e9;
    desc->penalty_course_on_unavailable         = 1e9;
    desc->penalty_cohort_courses_on_same_period = 1e9;

    desc->penalty_important_course_out_important_period = 10;
    desc->penalty_normal_course_out_important_period    = 0;
    desc->penalty_elective_in_important_period          = 2;

    desc->penalty_cohort_large_idle_gap_in_day              = 5;
    desc->penalty_cohort_large_continuous_period_in_day     = 5;
    desc->penalty_teacher_large_idle_gap_in_day             = 5;
    desc->penalty_teacher_large_continuous_period_in_day    = 5;
}

static void uetxl_set_desc_with_default_solver(UETXL_Desc *desc) {
    desc->solver_max_iter_num                   = 1000;
    desc->solver_tabu_tenure                    = 36;
    desc->solver_seed                           = 67;
    desc->solver_large_gap_period_num           = 2;
    desc->solver_large_continuous_period_num    = 3;
}

static void uetxl_set_desc_with_default_params(UETXL_Desc *desc) {
    uetxl_set_desc_with_default_penalty(desc);
    uetxl_set_desc_with_default_solver(desc);
}

#endif

#endif
