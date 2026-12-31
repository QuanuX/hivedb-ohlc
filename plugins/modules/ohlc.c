/* Copyright (c) 2026 QuanuX. SPDX-License-Identifier: AGPL-3.0-only */
#include <hivedb/plugin.h>

#include <stdlib.h>
#include <string.h>

typedef struct {
  const hivedb_plugin_tick_v1 *rows;
  uint64_t count;
} ohlc_context;

static int32_t HIVEDB_PLUGIN_CALL create(const hivedb_plugin_snapshot_v1 *source, void **out) {
  if (!out)
    return HIVEDB_PLUGIN_ERROR;
  *out = NULL;
  if (!source || source->size != sizeof(*source) ||
      (source->format != HIVEDB_PLUGIN_D01 && source->format != HIVEDB_PLUGIN_D02) ||
      (source->count && !source->rows) || source->count > SIZE_MAX / sizeof(*source->rows))
    return HIVEDB_PLUGIN_ERROR;
  ohlc_context *context = malloc(sizeof(*context));
  if (!context)
    return HIVEDB_PLUGIN_ERROR;
  context->rows = source->rows;
  context->count = source->count;
  *out = context;
  return HIVEDB_PLUGIN_OK;
}

static int earlier(const hivedb_plugin_tick_v1 *a, const hivedb_plugin_tick_v1 *b) {
  return a->exchange_ns < b->exchange_ns ||
         (a->exchange_ns == b->exchange_ns && a->arrival_seq < b->arrival_seq);
}

static int32_t HIVEDB_PLUGIN_CALL invoke(void *opaque, const void *input, void *output) {
  if (!opaque || !input || !output)
    return HIVEDB_PLUGIN_ERROR;
  hivedb_ohlc_query_v1 query;
  memcpy(&query, input, sizeof(query));
  if (query.first_ns > query.last_ns)
    return HIVEDB_PLUGIN_ERROR;

  const ohlc_context *context = opaque;
  const hivedb_plugin_tick_v1 *first = NULL, *last = NULL;
  hivedb_ohlc_result_v1 bar = {0};
  for (uint64_t i = 0; i < context->count; ++i) {
    const hivedb_plugin_tick_v1 *tick = context->rows + i;
    if (tick->arrival_seq > query.known_through)
      break; /* Verified D01 and D02 rows are in arrival order. */
    if (tick->exchange_ns < query.first_ns || tick->exchange_ns > query.last_ns)
      continue;
    if (!first || earlier(tick, first))
      first = tick;
    if (!last || earlier(last, tick))
      last = tick;
    if (!bar.count || tick->value > bar.high)
      bar.high = tick->value;
    if (!bar.count || tick->value < bar.low)
      bar.low = tick->value;
    ++bar.count;
  }
  if (!bar.count)
    return HIVEDB_PLUGIN_EMPTY;
  bar.open = first->value;
  bar.close = last->value;
  memcpy(output, &bar, sizeof(bar));
  return HIVEDB_PLUGIN_OK;
}

static void HIVEDB_PLUGIN_CALL destroy(void *context) { free(context); }

HIVEDB_PLUGIN_EXPORT const hivedb_plugin_descriptor_v1 *HIVEDB_PLUGIN_CALL
hivedb_plugin_query_v1(void) {
  static const hivedb_plugin_descriptor_v1 descriptor = {sizeof(hivedb_plugin_descriptor_v1),
                                                         HIVEDB_PLUGIN_ABI_V1,
                                                         HIVEDB_PLUGIN_CORE_V010,
                                                         HIVEDB_PLUGIN_READ_ONLY,
                                                         HIVEDB_PLUGIN_D01 | HIVEDB_PLUGIN_D02,
                                                         sizeof(hivedb_ohlc_query_v1),
                                                         sizeof(hivedb_ohlc_result_v1),
                                                         0,
                                                         HIVEDB_OHLC_V1,
                                                         "ohlc",
                                                         create,
                                                         invoke,
                                                         destroy};
  return &descriptor;
}
