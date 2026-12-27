/*
 * Generado por pixel-dsl (estrategia=c99, schemaVersion=1)
 * Función: Semana Laboral (L-V)
 * No editar manualmente: regenerar desde la especificación compilada.
 */

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PIXEL_DSL_SCHEMA_VERSION 1
#define PIXEL_DSL_NAME "Semana Laboral (L-V)"
#define PIXEL_DSL_DOMAIN "crons_grupo"
#define PIXEL_DSL_BIN "semana-cron"

typedef struct {
  int desde_hora;
  int hasta_hora;
  double peso;
  int tolerancia_minutos;
} MinimizeWindowRule;

typedef struct {
  const char *dias_cron;
  const char *dias_etiqueta;
  int inicio_min_hora;
  int inicio_max_hora;
  int duracion_horas;
  int pausa_min_horas;
  int pausa_max_horas;
  int pausa_en_medio;
  int terminar_como_pronto_hora;
  int terminar_como_tarde_hora;
  int minuto_mode; /* 0=en_punto, 1=media, 2=aleatorio, 3=fixed */
  int minuto_fixed;
  int margen_max_minutos;
  const MinimizeWindowRule *minimizar_franjas;
  int minimizar_count;
} CronRuleSpec;

typedef struct {
  const char *dia;
  const char *cron;
  const char *etiqueta;
  const char *titulo_upper;
} DayMeta;

typedef struct {
  int cantidad;
  int desde_hora;
  int hasta_hora;
} GroupEndWindowRule;

typedef struct {
  const DayMeta *dias;
  int dias_count;
  const CronRuleSpec *plantilla;
  int sin_repetir_inicio_exacto;
  int sin_repetir_pausa_exacta;
  const MinimizeWindowRule *minimizar_franjas;
  int minimizar_count;
  const GroupEndWindowRule *dias_con_fin_entre;
  int dias_con_fin_entre_count;
} CronGroupSpec;

typedef struct {
  int has_override;
  int min_minutes;
  int max_minutes;
} EndWindowOverride;

typedef struct {
  int desde_hora;
  int hasta_hora;
  int inicio_minutos_dia;
  int fin_minutos_dia;
  int duracion_minutos;
  int margen_minutos;
  char cron[32];
  char cron_inicio[32];
  char cron_fin[32];
} CronSegment;

typedef struct {
  uint32_t seed;
  const char *dias_cron;
  const char *dias_etiqueta;
  int inicio_hora;
  int fin_hora;
  int minuto;
  int fin_minuto;
  int duracion_total_minutos;
  int margen_total_minutos;
  int margen_primera_parada_minutos;
  int margen_final_segunda_minutos;
  int pausa_duracion_horas;
  int has_pausa_inicio;
  int pausa_inicio_hora;
  int pausa_inicio_minuto;
  int horas_activas[24];
  int horas_activas_count;
  int horas_pausa[24];
  int horas_pausa_count;
  CronSegment tramos[24];
  int tramos_count;
  int regla_ponderada_aplicada;
} CronSolution;

typedef struct {
  uint32_t state;
} Prng;

static const MinimizeWindowRule PLANTILLA_MIN_RULES[1] = { { 0, 0, 0.0, 0 } };
static const CronRuleSpec PLANTILLA_SPEC = {
  "1-5",
  "L-V",
  4,
  6,
  8,
  1,
  10,
  1,
  17,
  23,
  2,
  0,
  5,
  PLANTILLA_MIN_RULES,
  0
};

static const DayMeta GROUP_DAYS[5] = {
  { "lunes", "1", "LUN", "LUNES" },
  { "martes", "2", "MAR", "MARTES" },
  { "miercoles", "3", "MIE", "MIÉRCOLES" },
  { "jueves", "4", "JUE", "JUEVES" },
  { "viernes", "5", "VIE", "VIERNES" }
};

static const MinimizeWindowRule GROUP_MIN_RULES[1] = {
  { 9, 18, 0.90000000000000002, 60 }
};
static const GroupEndWindowRule GROUP_END_RULES[1] = {
  { 1, 19, 20 }
};

static const CronGroupSpec ROOT_GROUP_SPEC = {
  GROUP_DAYS,
  5,
  &PLANTILLA_SPEC,
  1,
  0,
  GROUP_MIN_RULES,
  1,
  GROUP_END_RULES,
  1
};
#define PIXEL_DSL_IS_GROUP 1

static double prng_next(Prng *rng) {
  rng->state = (uint32_t)(rng->state + 0x6d2b79f5U);
  uint32_t t = rng->state;
  t = (uint32_t)((t ^ (t >> 15)) * (1U | t));
  t = (uint32_t)((t + (uint32_t)((t ^ (t >> 7)) * (61U | t))) ^ t);
  return (double)((uint32_t)(t ^ (t >> 14))) / 4294967296.0;
}

static int pick_random_int(Prng *rng, int min_inc, int max_inc) {
  if (max_inc <= min_inc) return min_inc;
  int span = max_inc - min_inc + 1;
  return min_inc + (int)(prng_next(rng) * (double)span);
}

static uint32_t generate_entropy_seed(void) {
  uint32_t seed = 0U;
  FILE *f = fopen("/dev/urandom", "rb");
  if (f != NULL) {
    size_t got = fread(&seed, 1, sizeof(seed), f);
    fclose(f);
    if (got == sizeof(seed) && seed != 0U) {
      return seed;
    }
  }
  seed = (uint32_t)time(NULL) ^ (uint32_t)clock() ^ 0x9e3779b9U;
  return seed;
}

static void format_single_point_cron(char *dst, size_t cap, int total_minutes, const char *dias_cron) {
  int h = total_minutes / 60;
  int m = total_minutes % 60;
  snprintf(dst, cap, "%d %d * * %s", m, h, dias_cron);
}

static void format_cron_range(char *dst, size_t cap, int minute, int from_h, int to_h, const char *dias_cron) {
  if (from_h == to_h) {
    snprintf(dst, cap, "%d %d * * %s", minute, from_h, dias_cron);
  } else {
    snprintf(dst, cap, "%d %d-%d * * %s", minute, from_h, to_h, dias_cron);
  }
}

#if PIXEL_DSL_IS_GROUP
static void format_duration_hm(char *dst, size_t cap, int total_minutes) {
  int h = total_minutes / 60;
  int m = total_minutes % 60;
  if (m == 0) {
    snprintf(dst, cap, "%dh", h);
  } else {
    snprintf(dst, cap, "%dh%02dm", h, m);
  }
}

static void format_minutes_of_day(char *dst, size_t cap, int total_minutes) {
  int clamped = ((total_minutes % 1440) + 1440) % 1440;
  snprintf(dst, cap, "%02d:%02d", clamped / 60, clamped % 60);
}
#endif

static int get_base_minute_candidates(const CronRuleSpec *spec, int out[60]) {
  if (spec->minuto_mode == 0) {
    out[0] = 0;
    return 1;
  }
  if (spec->minuto_mode == 1) {
    out[0] = 30;
    return 1;
  }
  if (spec->minuto_mode == 2) {
    for (int m = 0; m < 60; m++) out[m] = m;
    return 60;
  }
  out[0] = spec->minuto_fixed;
  return 1;
}

static int get_allowed_margin_range(
  const CronRuleSpec *spec,
  int start_hour,
  int start_minute,
  int pause_hours,
  const EndWindowOverride *end_override,
  int *out_min,
  int *out_max
) {
  int total_span = spec->duracion_horas + pause_hours;
  int base_end = (spec->margen_max_minutos > 0)
    ? (start_hour * 60 + start_minute + total_span * 60)
    : ((start_hour + total_span - 1) * 60 + start_minute);
  int min_end = (spec->terminar_como_pronto_hora >= 0 ? spec->terminar_como_pronto_hora : 0) * 60;
  int max_end = spec->terminar_como_tarde_hora * 60;

  if (end_override != NULL && end_override->has_override) {
    if (end_override->min_minutes > min_end) min_end = end_override->min_minutes;
    if (end_override->max_minutes < max_end) max_end = end_override->max_minutes;
  }

  if (min_end > max_end) return 0;

  if (spec->margen_max_minutos == 0) {
    if (base_end >= min_end && base_end <= max_end) {
      *out_min = 0;
      *out_max = 0;
      return 1;
    }
    return 0;
  }

  int lo = min_end - base_end;
  if (lo < 0) lo = 0;
  int hi = max_end - base_end;
  if (hi > spec->margen_max_minutos) hi = spec->margen_max_minutos;
  if (lo > hi) return 0;

  *out_min = lo;
  *out_max = hi;
  return 1;
}

static int get_valid_pause_hours(
  const CronRuleSpec *spec,
  int start_hour,
  int start_minute,
  const EndWindowOverride *end_override,
  int out[24]
) {
  int count = 0;
  for (int p = spec->pausa_min_horas; p <= spec->pausa_max_horas; p++) {
    int lo = 0, hi = 0;
    if (get_allowed_margin_range(spec, start_hour, start_minute, p, end_override, &lo, &hi)) {
      out[count++] = p;
    }
  }
  return count;
}

static int get_valid_minutes_for_start_hour(
  const CronRuleSpec *spec,
  int start_hour,
  const EndWindowOverride *end_override,
  int out[60]
) {
  int base[60];
  int base_count = get_base_minute_candidates(spec, base);
  int count = 0;
  int pauses[24];
  for (int i = 0; i < base_count; i++) {
    if (get_valid_pause_hours(spec, start_hour, base[i], end_override, pauses) > 0) {
      out[count++] = base[i];
    }
  }
  return count;
}

static int get_valid_start_hours(
  const CronRuleSpec *spec,
  const EndWindowOverride *end_override,
  int out[24]
) {
  int count = 0;
  int mins[60];
  for (int h = spec->inicio_min_hora; h <= spec->inicio_max_hora; h++) {
    if (get_valid_minutes_for_start_hour(spec, h, end_override, mins) > 0) {
      out[count++] = h;
    }
  }
  return count;
}

static int compute_overlap_minutes(
  const CronSolution *sol,
  const MinimizeWindowRule *rules,
  int rules_count
) {
  int total = 0;
  for (int r = 0; r < rules_count; r++) {
    int r_start = rules[r].desde_hora * 60;
    int r_end = rules[r].hasta_hora * 60;
    for (int s = 0; s < sol->tramos_count; s++) {
      int a0 = sol->tramos[s].inicio_minutos_dia;
      int a1 = sol->tramos[s].fin_minutos_dia;
      int lo = a0 > r_start ? a0 : r_start;
      int hi = a1 < r_end ? a1 : r_end;
      if (hi > lo) total += (hi - lo);
    }
  }
  return total;
}

static void build_solution_candidate(
  const CronRuleSpec *spec,
  uint32_t seed,
  int inicio_hora,
  int minuto,
  int pausa_duracion_horas,
  int pause_offset,
  int margen_total_minutos,
  int margen_primera_parada,
  const char *dow_cron,
  const char *dow_label,
  int regla_ponderada_aplicada,
  CronSolution *sol
) {
  memset(sol, 0, sizeof(*sol));
  sol->seed = seed;
  sol->dias_cron = dow_cron != NULL ? dow_cron : spec->dias_cron;
  sol->dias_etiqueta = dow_label != NULL ? dow_label : spec->dias_etiqueta;
  sol->inicio_hora = inicio_hora;
  sol->minuto = minuto;
  sol->pausa_duracion_horas = pausa_duracion_horas;
  sol->regla_ponderada_aplicada = regla_ponderada_aplicada;

  int total_span = spec->duracion_horas + pausa_duracion_horas;
  int pause_set[48];
  memset(pause_set, 0, sizeof(pause_set));

  if (pausa_duracion_horas > 0) {
    int pause_start = inicio_hora + pause_offset;
    for (int i = 0; i < pausa_duracion_horas; i++) {
      int ph = pause_start + i;
      sol->horas_pausa[sol->horas_pausa_count++] = ph;
      if (ph >= 0 && ph < 48) pause_set[ph] = 1;
    }
  }

  for (int h = inicio_hora; h <= inicio_hora + total_span - 1; h++) {
    if (h >= 0 && h < 48 && !pause_set[h]) {
      sol->horas_activas[sol->horas_activas_count++] = h;
    }
  }

  if (spec->margen_max_minutos == 0) {
    sol->fin_hora = inicio_hora + total_span - 1;
    sol->fin_minuto = minuto;
    sol->duracion_total_minutos = spec->duracion_horas * 60;
    if (sol->horas_pausa_count > 0) {
      sol->has_pausa_inicio = 1;
      sol->pausa_inicio_hora = sol->horas_pausa[0];
      sol->pausa_inicio_minuto = minuto;
    }

    if (sol->horas_activas_count > 0) {
      int seg_start = sol->horas_activas[0];
      int prev = seg_start;
      int seg_len = 1;
      for (int i = 1; i <= sol->horas_activas_count; i++) {
        if (i < sol->horas_activas_count && sol->horas_activas[i] == prev + 1) {
          prev = sol->horas_activas[i];
          seg_len++;
        } else {
          CronSegment *seg = &sol->tramos[sol->tramos_count++];
          seg->desde_hora = seg_start;
          seg->hasta_hora = prev;
          seg->inicio_minutos_dia = seg_start * 60 + minuto;
          seg->fin_minutos_dia = (prev + 1) * 60 + minuto;
          seg->duracion_minutos = seg_len * 60;
          seg->margen_minutos = 0;
          format_cron_range(seg->cron, sizeof(seg->cron), minuto, seg_start, prev, sol->dias_cron);
          format_single_point_cron(seg->cron_inicio, sizeof(seg->cron_inicio), seg->inicio_minutos_dia, sol->dias_cron);
          format_single_point_cron(seg->cron_fin, sizeof(seg->cron_fin), seg->fin_minutos_dia, sol->dias_cron);
          if (i < sol->horas_activas_count) {
            seg_start = sol->horas_activas[i];
            prev = seg_start;
            seg_len = 1;
          }
        }
      }
    }
    return;
  }

  int start_total_min = inicio_hora * 60 + minuto;
  int has_two_blocks = (pausa_duracion_horas > 0 && spec->pausa_en_medio) ? 1 : 0;
  int m1 = has_two_blocks ? margen_primera_parada : 0;
  int m2 = margen_total_minutos - m1;

  sol->margen_total_minutos = margen_total_minutos;
  sol->margen_primera_parada_minutos = m1;
  sol->margen_final_segunda_minutos = m2;

  if (has_two_blocks) {
    int b1_base_h = pause_offset;
    int b2_base_h = spec->duracion_horas - pause_offset;
    int b1_start = start_total_min;
    int b1_dur = b1_base_h * 60 + m1;
    int b1_end = b1_start + b1_dur;
    int b2_start = b1_end + pausa_duracion_horas * 60;
    int b2_dur = b2_base_h * 60 + m2;
    int b2_end = b2_start + b2_dur;

    sol->has_pausa_inicio = 1;
    sol->pausa_inicio_hora = ((b1_end % 1440) + 1440) % 1440 / 60;
    sol->pausa_inicio_minuto = ((b1_end % 1440) + 1440) % 1440 % 60;

    CronSegment *s1 = &sol->tramos[sol->tramos_count++];
    s1->desde_hora = b1_start / 60;
    s1->hasta_hora = b1_end / 60;
    s1->inicio_minutos_dia = b1_start;
    s1->fin_minutos_dia = b1_end;
    s1->duracion_minutos = b1_dur;
    s1->margen_minutos = m1;
    format_single_point_cron(s1->cron_inicio, sizeof(s1->cron_inicio), b1_start, sol->dias_cron);
    format_single_point_cron(s1->cron_fin, sizeof(s1->cron_fin), b1_end, sol->dias_cron);
    snprintf(s1->cron, sizeof(s1->cron), "%s", s1->cron_inicio);

    CronSegment *s2 = &sol->tramos[sol->tramos_count++];
    s2->desde_hora = b2_start / 60;
    s2->hasta_hora = b2_end / 60;
    s2->inicio_minutos_dia = b2_start;
    s2->fin_minutos_dia = b2_end;
    s2->duracion_minutos = b2_dur;
    s2->margen_minutos = m2;
    format_single_point_cron(s2->cron_inicio, sizeof(s2->cron_inicio), b2_start, sol->dias_cron);
    format_single_point_cron(s2->cron_fin, sizeof(s2->cron_fin), b2_end, sol->dias_cron);
    snprintf(s2->cron, sizeof(s2->cron), "%s", s2->cron_inicio);
  } else {
    int b_start = start_total_min;
    int b_dur = spec->duracion_horas * 60 + margen_total_minutos;
    int b_end = b_start + b_dur;

    CronSegment *s1 = &sol->tramos[sol->tramos_count++];
    s1->desde_hora = b_start / 60;
    s1->hasta_hora = b_end / 60;
    s1->inicio_minutos_dia = b_start;
    s1->fin_minutos_dia = b_end;
    s1->duracion_minutos = b_dur;
    s1->margen_minutos = margen_total_minutos;
    format_single_point_cron(s1->cron_inicio, sizeof(s1->cron_inicio), b_start, sol->dias_cron);
    format_single_point_cron(s1->cron_fin, sizeof(s1->cron_fin), b_end, sol->dias_cron);
    snprintf(s1->cron, sizeof(s1->cron), "%s", s1->cron_inicio);
  }

  CronSegment *last = &sol->tramos[sol->tramos_count - 1];
  sol->fin_hora = last->fin_minutos_dia / 60;
  sol->fin_minuto = last->fin_minutos_dia % 60;
  int sum_dur = 0;
  for (int i = 0; i < sol->tramos_count; i++) sum_dur += sol->tramos[i].duracion_minutos;
  sol->duracion_total_minutos = sum_dur;
}

typedef struct {
  int inicio_hora;
  int minuto;
  int pausa_duracion_horas;
  int pause_offset;
  int margen_total_minutos;
  int margen_primera_parada;
  int overlap;
} ScoredCandidate;

static int solve_cron_spec(
  const CronRuleSpec *spec,
  uint32_t seed,
  const char *dow_cron,
  const char *dow_label,
  int force_minimize, /* -1=auto, 0=false, 1=true */
  const MinimizeWindowRule *extra_min_rules,
  int extra_min_count,
  const EndWindowOverride *end_override,
  CronSolution *out_sol
) {
  Prng rng = { seed };
  int valid_starts[24];
  int valid_starts_count = get_valid_start_hours(spec, end_override, valid_starts);
  if (valid_starts_count == 0) return 0;

  MinimizeWindowRule all_rules[32];
  int all_count = 0;
  for (int i = 0; i < spec->minimizar_count && all_count < 32; i++) {
    all_rules[all_count++] = spec->minimizar_franjas[i];
  }
  for (int i = 0; i < extra_min_count && all_count < 32; i++) {
    all_rules[all_count++] = extra_min_rules[i];
  }

  MinimizeWindowRule active_rules[32];
  int active_count = 0;
  if (force_minimize == 1) {
    for (int i = 0; i < all_count; i++) active_rules[active_count++] = all_rules[i];
  } else if (force_minimize == 0) {
    active_count = 0;
  } else {
    for (int i = 0; i < all_count; i++) {
      if (prng_next(&rng) < all_rules[i].peso) {
        active_rules[active_count++] = all_rules[i];
      }
    }
  }

  if (active_count > 0) {
    size_t cap = 256;
    size_t count = 0;
    ScoredCandidate *scored = (ScoredCandidate *)malloc(cap * sizeof(ScoredCandidate));
    if (scored == NULL) return 0;

    int best_overlap = INT_MAX;
    int total_tolerance = 0;
    for (int i = 0; i < active_count; i++) {
      total_tolerance += active_rules[i].tolerancia_minutos;
    }

    int valid_mins[60];
    int valid_pauses[24];
    for (int si = 0; si < valid_starts_count; si++) {
      int inicio_hora = valid_starts[si];
      int mins_count = get_valid_minutes_for_start_hour(spec, inicio_hora, end_override, valid_mins);
      if (mins_count == 0) continue;

      int minuto = valid_mins[pick_random_int(&rng, 0, mins_count - 1)];
      int pauses_count = get_valid_pause_hours(spec, inicio_hora, minuto, end_override, valid_pauses);

      for (int pi = 0; pi < pauses_count; pi++) {
        int pausa_h = valid_pauses[pi];
        int m_lo = 0, m_hi = 0;
        if (!get_allowed_margin_range(spec, inicio_hora, minuto, pausa_h, end_override, &m_lo, &m_hi)) {
          continue;
        }
        int min_off = pausa_h > 0 ? (spec->pausa_en_medio ? 1 : 0) : spec->duracion_horas;
        int max_off = pausa_h > 0
          ? (spec->pausa_en_medio ? spec->duracion_horas - 1 : spec->duracion_horas)
          : spec->duracion_horas;

        for (int off = min_off; off <= max_off; off++) {
          int margen_total = pick_random_int(&rng, m_lo, m_hi);
          int has_two = (pausa_h > 0 && spec->pausa_en_medio) ? 1 : 0;
          int m1 = has_two ? pick_random_int(&rng, 0, margen_total) : 0;

          CronSolution tmp;
          build_solution_candidate(
            spec, seed, inicio_hora, minuto, pausa_h, off, margen_total, m1,
            dow_cron, dow_label, 1, &tmp
          );
          int ov = compute_overlap_minutes(&tmp, active_rules, active_count);
          if (ov < best_overlap) best_overlap = ov;

          if (count == cap) {
            cap *= 2;
            ScoredCandidate *grown = (ScoredCandidate *)realloc(scored, cap * sizeof(ScoredCandidate));
            if (grown == NULL) {
              free(scored);
              return 0;
            }
            scored = grown;
          }
          scored[count].inicio_hora = inicio_hora;
          scored[count].minuto = minuto;
          scored[count].pausa_duracion_horas = pausa_h;
          scored[count].pause_offset = off;
          scored[count].margen_total_minutos = margen_total;
          scored[count].margen_primera_parada = m1;
          scored[count].overlap = ov;
          count++;
        }
      }
    }

    int threshold = best_overlap + total_tolerance;
    size_t eligible_count = 0;
    for (size_t i = 0; i < count; i++) {
      if (scored[i].overlap <= threshold) eligible_count++;
    }

    if (eligible_count > 0) {
      size_t pick = (size_t)pick_random_int(&rng, 0, (int)eligible_count - 1);
      size_t seen = 0;
      for (size_t i = 0; i < count; i++) {
        if (scored[i].overlap <= threshold) {
          if (seen == pick) {
            build_solution_candidate(
              spec, seed,
              scored[i].inicio_hora,
              scored[i].minuto,
              scored[i].pausa_duracion_horas,
              scored[i].pause_offset,
              scored[i].margen_total_minutos,
              scored[i].margen_primera_parada,
              dow_cron, dow_label, 1, out_sol
            );
            free(scored);
            return 1;
          }
          seen++;
        }
      }
    }
    free(scored);
  }

  int inicio_hora = valid_starts[pick_random_int(&rng, 0, valid_starts_count - 1)];
  int valid_mins[60];
  int mins_count = get_valid_minutes_for_start_hour(spec, inicio_hora, end_override, valid_mins);
  int minuto = valid_mins[pick_random_int(&rng, 0, mins_count - 1)];
  int valid_pauses[24];
  int pauses_count = get_valid_pause_hours(spec, inicio_hora, minuto, end_override, valid_pauses);
  int pausa_h = valid_pauses[pick_random_int(&rng, 0, pauses_count - 1)];

  int pause_offset = spec->duracion_horas;
  if (pausa_h > 0) {
    int min_off = spec->pausa_en_medio ? 1 : 0;
    int max_off = spec->pausa_en_medio ? spec->duracion_horas - 1 : spec->duracion_horas;
    pause_offset = pick_random_int(&rng, min_off, max_off);
  }

  int m_lo = 0, m_hi = 0;
  int margen_total = 0;
  if (get_allowed_margin_range(spec, inicio_hora, minuto, pausa_h, end_override, &m_lo, &m_hi)) {
    margen_total = pick_random_int(&rng, m_lo, m_hi);
  }
  int has_two = (pausa_h > 0 && spec->pausa_en_medio) ? 1 : 0;
  int m1 = has_two ? pick_random_int(&rng, 0, margen_total) : 0;

  build_solution_candidate(
    spec, seed, inicio_hora, minuto, pausa_h, pause_offset, margen_total, m1,
    dow_cron, dow_label, 0, out_sol
  );
  return 1;
}

static int verify_cron_solution(
  const CronRuleSpec *spec,
  const CronSolution *sol,
  const char *expected_dow
) {
  const char *dow = expected_dow != NULL ? expected_dow : spec->dias_cron;
  if (strcmp(sol->dias_cron, dow) != 0) return 0;
  if (sol->inicio_hora < spec->inicio_min_hora || sol->inicio_hora > spec->inicio_max_hora) return 0;
  if (sol->horas_activas_count != spec->duracion_horas) return 0;
  if (
    sol->pausa_duracion_horas < spec->pausa_min_horas ||
    sol->pausa_duracion_horas > spec->pausa_max_horas ||
    sol->horas_pausa_count != sol->pausa_duracion_horas
  ) {
    return 0;
  }
  int end_min = sol->fin_hora * 60 + sol->fin_minuto;
  if (end_min > spec->terminar_como_tarde_hora * 60) return 0;
  if (spec->terminar_como_pronto_hora >= 0 && end_min < spec->terminar_como_pronto_hora * 60) return 0;
  if (
    sol->duracion_total_minutos < spec->duracion_horas * 60 ||
    sol->duracion_total_minutos > spec->duracion_horas * 60 + spec->margen_max_minutos
  ) {
    return 0;
  }
  if (sol->margen_primera_parada_minutos + sol->margen_final_segunda_minutos != sol->margen_total_minutos) {
    return 0;
  }
  int sum_seg = 0;
  for (int i = 0; i < sol->tramos_count; i++) sum_seg += sol->tramos[i].duracion_minutos;
  if (sum_seg != sol->duracion_total_minutos) return 0;

  if (spec->margen_max_minutos > 0 && sol->tramos_count == 2) {
    int gap = sol->tramos[1].inicio_minutos_dia - sol->tramos[0].fin_minutos_dia;
    if (gap != sol->pausa_duracion_horas * 60) return 0;
  }
  return 1;
}

static void print_json_escaped(const char *s) {
  putchar('"');
  for (; *s != '\0'; s++) {
    if (*s == '"' || *s == '\\') {
      putchar('\\');
      putchar(*s);
    } else if (*s == '\n') {
      fputs("\\n", stdout);
    } else {
      putchar(*s);
    }
  }
  putchar('"');
}

static void print_day_tsv(const CronSolution *sol, const char *day_tag, int margin_mode) {
  for (int i = 0; i < sol->tramos_count; i++) {
    const CronSegment *seg = &sol->tramos[i];
    if (margin_mode) {
      printf(
        "%d\t%d\t*\t*\t%s\t%s\t%d\tstart\n",
        seg->inicio_minutos_dia % 60,
        seg->inicio_minutos_dia / 60,
        sol->dias_cron,
        day_tag,
        i + 1
      );
      printf(
        "%d\t%d\t*\t*\t%s\t%s\t%d\tstop\n",
        seg->fin_minutos_dia % 60,
        seg->fin_minutos_dia / 60,
        sol->dias_cron,
        day_tag,
        i + 1
      );
    } else if (seg->desde_hora == seg->hasta_hora) {
      printf(
        "%d\t%d\t*\t*\t%s\t%s\t%d\ttick\n",
        sol->minuto,
        seg->desde_hora,
        sol->dias_cron,
        day_tag,
        i + 1
      );
    } else {
      printf(
        "%d\t%d-%d\t*\t*\t%s\t%s\t%d\ttick\n",
        sol->minuto,
        seg->desde_hora,
        seg->hasta_hora,
        sol->dias_cron,
        day_tag,
        i + 1
      );
    }
  }
}

static void print_day_json_crons(const CronSolution *sol, int margin_mode, int *first) {
  for (int i = 0; i < sol->tramos_count; i++) {
    const CronSegment *seg = &sol->tramos[i];
    if (margin_mode) {
      if (!*first) fputs(", ", stdout);
      *first = 0;
      print_json_escaped(seg->cron_inicio);
      fputs(", ", stdout);
      print_json_escaped(seg->cron_fin);
    } else {
      if (!*first) fputs(", ", stdout);
      *first = 0;
      print_json_escaped(seg->cron);
    }
  }
}

static void print_day_json_events(const CronSolution *sol, const char *day_tag, int margin_mode, int *first) {
  for (int i = 0; i < sol->tramos_count; i++) {
    const CronSegment *seg = &sol->tramos[i];
    if (margin_mode) {
      if (!*first) fputs(",\n", stdout);
      *first = 0;
      printf(
        "    {\"minuto\": %d, \"hora\": \"%d\", \"dom\": \"*\", \"mes\": \"*\", \"dow\": \"%s\", \"diaEtiqueta\": \"%s\", \"tramo\": %d, \"evento\": \"start\", \"cron\": \"%s\", \"margenMinutos\": 0},\n",
        seg->inicio_minutos_dia % 60,
        seg->inicio_minutos_dia / 60,
        sol->dias_cron,
        day_tag,
        i + 1,
        seg->cron_inicio
      );
      printf(
        "    {\"minuto\": %d, \"hora\": \"%d\", \"dom\": \"*\", \"mes\": \"*\", \"dow\": \"%s\", \"diaEtiqueta\": \"%s\", \"tramo\": %d, \"evento\": \"stop\", \"cron\": \"%s\", \"margenMinutos\": %d}",
        seg->fin_minutos_dia % 60,
        seg->fin_minutos_dia / 60,
        sol->dias_cron,
        day_tag,
        i + 1,
        seg->cron_fin,
        seg->margen_minutos
      );
    } else {
      char hour_buf[16];
      if (seg->desde_hora == seg->hasta_hora) {
        snprintf(hour_buf, sizeof(hour_buf), "%d", seg->desde_hora);
      } else {
        snprintf(hour_buf, sizeof(hour_buf), "%d-%d", seg->desde_hora, seg->hasta_hora);
      }
      if (!*first) fputs(",\n", stdout);
      *first = 0;
      printf(
        "    {\"minuto\": %d, \"hora\": \"%s\", \"dom\": \"*\", \"mes\": \"*\", \"dow\": \"%s\", \"diaEtiqueta\": \"%s\", \"tramo\": %d, \"evento\": \"tick\", \"cron\": \"%s\", \"margenMinutos\": 0}",
        sol->minuto,
        hour_buf,
        sol->dias_cron,
        day_tag,
        i + 1,
        seg->cron
      );
    }
  }
}

static void print_usage(void) {
  fprintf(stderr, "Uso: %s [--seed=<uint32>] [--format=cron|tsv|json]\n", PIXEL_DSL_BIN);
}

int main(int argc, char **argv) {
  int has_seed = 0;
  uint32_t seed = 0U;
  const char *format = "cron";

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      print_usage();
      return 0;
    } else if (strncmp(argv[i], "--seed=", 7) == 0) {
      char *endptr = NULL;
      unsigned long parsed = strtoul(argv[i] + 7, &endptr, 10);
      if (endptr == argv[i] + 7 || *endptr != '\0') {
        fprintf(stderr, "Semilla inválida: %s\n", argv[i] + 7);
        return 1;
      }
      seed = (uint32_t)parsed;
      has_seed = 1;
    } else if (strncmp(argv[i], "--format=", 9) == 0) {
      format = argv[i] + 9;
      if (strcmp(format, "cron") != 0 && strcmp(format, "tsv") != 0 && strcmp(format, "json") != 0) {
        fprintf(stderr, "Formato no soportado: %s\n", format);
        return 1;
      }
    } else {
      fprintf(stderr, "Argumento desconocido: %s\n", argv[i]);
      print_usage();
      return 1;
    }
  }

  if (!has_seed) {
    seed = generate_entropy_seed();
  }

#if PIXEL_DSL_IS_GROUP
  const CronGroupSpec *gspec = &ROOT_GROUP_SPEC;
  Prng master_rng = { seed };

  MinimizeWindowRule combined_rules[32];
  int combined_count = 0;
  for (int i = 0; i < gspec->plantilla->minimizar_count && combined_count < 32; i++) {
    combined_rules[combined_count++] = gspec->plantilla->minimizar_franjas[i];
  }
  for (int i = 0; i < gspec->minimizar_count && combined_count < 32; i++) {
    combined_rules[combined_count++] = gspec->minimizar_franjas[i];
  }

  int has_weighted = combined_count > 0 ? 1 : 0;
  int apply_weighted_week = 0;
  if (has_weighted) {
    apply_weighted_week = 1;
    for (int i = 0; i < combined_count; i++) {
      if (!(prng_next(&master_rng) < combined_rules[i].peso)) {
        apply_weighted_week = 0;
        break;
      }
    }
  }

  EndWindowOverride day_overrides[7];
  memset(day_overrides, 0, sizeof(day_overrides));
  if (gspec->dias_con_fin_entre_count > 0) {
    int avail[7];
    int avail_count = gspec->dias_count;
    for (int i = 0; i < avail_count; i++) avail[i] = i;

    for (int r = 0; r < gspec->dias_con_fin_entre_count; r++) {
      int min_m = gspec->dias_con_fin_entre[r].desde_hora * 60;
      int max_m = gspec->dias_con_fin_entre[r].hasta_hora * 60 - 1;
      for (int k = 0; k < gspec->dias_con_fin_entre[r].cantidad && avail_count > 0; k++) {
        int pick_pos = pick_random_int(&master_rng, 0, avail_count - 1);
        int day_idx = avail[pick_pos];
        for (int s = pick_pos; s < avail_count - 1; s++) avail[s] = avail[s + 1];
        avail_count--;
        day_overrides[day_idx].has_override = 1;
        day_overrides[day_idx].min_minutes = min_m;
        day_overrides[day_idx].max_minutes = max_m;
      }
    }
  }

  CronSolution day_solutions[7];
  int used_starts[7];
  int used_starts_count = 0;
  int used_pauses[7];
  int used_pauses_count = 0;

  for (int d = 0; d < gspec->dias_count; d++) {
    int found = 0;
    for (int attempt = 0; attempt < 512; attempt++) {
      uint32_t sub_seed = (uint32_t)(prng_next(&master_rng) * 4294967295.0);
      CronSolution cand;
      if (
        !solve_cron_spec(
          gspec->plantilla,
          sub_seed,
          gspec->dias[d].cron,
          gspec->dias[d].etiqueta,
          has_weighted ? apply_weighted_week : -1,
          gspec->minimizar_franjas,
          gspec->minimizar_count,
          day_overrides[d].has_override ? &day_overrides[d] : NULL,
          &cand
        )
      ) {
        continue;
      }

      int start_key = cand.inicio_hora * 60 + cand.minuto;
      int pause_key = cand.has_pausa_inicio ? (cand.pausa_inicio_hora * 60 + cand.pausa_inicio_minuto) : -1;

      int dup = 0;
      if (gspec->sin_repetir_inicio_exacto) {
        for (int u = 0; u < used_starts_count; u++) {
          if (used_starts[u] == start_key) {
            dup = 1;
            break;
          }
        }
      }
      if (!dup && gspec->sin_repetir_pausa_exacta && pause_key >= 0) {
        for (int u = 0; u < used_pauses_count; u++) {
          if (used_pauses[u] == pause_key) {
            dup = 1;
            break;
          }
        }
      }
      if (dup) continue;

      used_starts[used_starts_count++] = start_key;
      if (pause_key >= 0) used_pauses[used_pauses_count++] = pause_key;
      day_solutions[d] = cand;
      found = 1;
      break;
    }

    if (!found) {
      fprintf(stderr, "Error: no se pudo resolver combinación única para %s\n", gspec->dias[d].etiqueta);
      return 2;
    }
  }

  /* Independent verification before emitting any output */
  for (int d = 0; d < gspec->dias_count; d++) {
    if (!verify_cron_solution(gspec->plantilla, &day_solutions[d], gspec->dias[d].cron)) {
      fprintf(stderr, "Error de verificación en día %s\n", gspec->dias[d].etiqueta);
      return 2;
    }
  }
  for (int r = 0; r < gspec->dias_con_fin_entre_count; r++) {
    int matching = 0;
    for (int d = 0; d < gspec->dias_count; d++) {
      int end_m = day_solutions[d].fin_hora * 60 + day_solutions[d].fin_minuto;
      if (end_m >= gspec->dias_con_fin_entre[r].desde_hora * 60 && end_m < gspec->dias_con_fin_entre[r].hasta_hora * 60) {
        matching++;
      }
    }
    if (matching < gspec->dias_con_fin_entre[r].cantidad) {
      fprintf(stderr, "Error de verificación en regla diasConFinEntre\n");
      return 2;
    }
  }

  int margin_mode = gspec->plantilla->margen_max_minutos > 0 ? 1 : 0;
  if (strcmp(format, "tsv") == 0) {
    printf("# seed=%u verified=ok\n", seed);
    for (int d = 0; d < gspec->dias_count; d++) {
      print_day_tsv(&day_solutions[d], gspec->dias[d].etiqueta, margin_mode);
    }
  } else if (strcmp(format, "json") == 0) {
    printf("{\n  \"schemaVersion\": %d,\n  \"nombre\": ", PIXEL_DSL_SCHEMA_VERSION);
    print_json_escaped(PIXEL_DSL_NAME);
    printf(",\n  \"dominio\": \"%s\",\n  \"seed\": %u,\n  \"verified\": true,\n  \"reglaPonderadaAplicada\": %s,\n  \"crons\": [", PIXEL_DSL_DOMAIN, seed, apply_weighted_week ? "true" : "false");
    int first_cron = 1;
    for (int d = 0; d < gspec->dias_count; d++) {
      print_day_json_crons(&day_solutions[d], margin_mode, &first_cron);
    }
    fputs("],\n  \"eventos\": [\n", stdout);
    int first_ev = 1;
    for (int d = 0; d < gspec->dias_count; d++) {
      print_day_json_events(&day_solutions[d], gspec->dias[d].etiqueta, margin_mode, &first_ev);
    }
    fputs("\n  ]\n}\n", stdout);
  } else {
    for (int d = 0; d < gspec->dias_count; d++) {
      char dur_buf[16];
      format_duration_hm(dur_buf, sizeof(dur_buf), day_solutions[d].duracion_total_minutos);
      printf("# %s (%s)\n", gspec->dias[d].titulo_upper, dur_buf);
      if (margin_mode) {
        for (int i = 0; i < day_solutions[d].tramos_count; i++) {
          const CronSegment *seg = &day_solutions[d].tramos[i];
          char s_txt[8], e_txt[8];
          format_minutes_of_day(s_txt, sizeof(s_txt), seg->inicio_minutos_dia);
          format_minutes_of_day(e_txt, sizeof(e_txt), seg->fin_minutos_dia);
          printf("%s  # T%d inicio (%s)\n", seg->cron_inicio, i + 1, s_txt);
          printf(
            "%s  # T%d %s (%s, +%dm)\n",
            seg->cron_fin,
            i + 1,
            i == 0 ? "parada" : "fin",
            e_txt,
            seg->margen_minutos
          );
        }
      } else {
        for (int i = 0; i < day_solutions[d].tramos_count; i++) {
          printf("%s\n", day_solutions[d].tramos[i].cron);
        }
      }
    }
  }
#else
  CronSolution sol;
  if (!solve_cron_spec(&ROOT_SINGLE_SPEC, seed, NULL, NULL, -1, NULL, 0, NULL, &sol)) {
    fprintf(stderr, "Error: no existen soluciones válidas\n");
    return 2;
  }
  if (!verify_cron_solution(&ROOT_SINGLE_SPEC, &sol, NULL)) {
    fprintf(stderr, "Error de verificación\n");
    return 2;
  }

  int margin_mode = ROOT_SINGLE_SPEC.margen_max_minutos > 0 ? 1 : 0;
  if (strcmp(format, "tsv") == 0) {
    printf("# seed=%u verified=ok\n", seed);
    print_day_tsv(&sol, ROOT_SINGLE_SPEC.dias_etiqueta, margin_mode);
  } else if (strcmp(format, "json") == 0) {
    printf("{\n  \"schemaVersion\": %d,\n  \"nombre\": ", PIXEL_DSL_SCHEMA_VERSION);
    print_json_escaped(PIXEL_DSL_NAME);
    printf(",\n  \"dominio\": \"%s\",\n  \"seed\": %u,\n  \"verified\": true,\n  \"crons\": [", PIXEL_DSL_DOMAIN, seed);
    int first_cron = 1;
    print_day_json_crons(&sol, margin_mode, &first_cron);
    fputs("],\n  \"eventos\": [\n", stdout);
    int first_ev = 1;
    print_day_json_events(&sol, ROOT_SINGLE_SPEC.dias_etiqueta, margin_mode, &first_ev);
    fputs("\n  ]\n}\n", stdout);
  } else {
    for (int i = 0; i < sol.tramos_count; i++) {
      if (margin_mode) {
        printf("%s\n%s\n", sol.tramos[i].cron_inicio, sol.tramos[i].cron_fin);
      } else {
        printf("%s\n", sol.tramos[i].cron);
      }
    }
  }
#endif

  return 0;
}
