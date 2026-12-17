#include "telemetry/history/virshhub-ring-buffer.h"

#include <string.h>

typedef struct
{
  uint64_t seq;
  double   value;
} MonoEntry;

typedef struct
{
  MonoEntry *data;
  size_t     cap;
  size_t     head;
  size_t     len;
} MonoDeque;

struct _VirshHubRingBuffer
{
  VirshHubSample *samples;
  size_t         capacity;
  size_t         head;
  size_t         count;
  uint64_t       next_seq;
  double         sum;
  size_t         valid_count;
  MonoDeque      min_q;
  MonoDeque      max_q;
};

static void
mono_deque_init (MonoDeque *q, size_t cap)
{
  q->data = g_new0 (MonoEntry, cap);
  q->cap = cap;
  q->head = 0;
  q->len = 0;
}

static void
mono_deque_clear (MonoDeque *q)
{
  q->head = 0;
  q->len = 0;
}

static void
mono_deque_free (MonoDeque *q)
{
  g_clear_pointer (&q->data, g_free);
  q->cap = 0;
  q->head = 0;
  q->len = 0;
}

static inline MonoEntry *
mono_deque_front (const MonoDeque *q)
{
  return &q->data[q->head];
}

static inline MonoEntry *
mono_deque_back (const MonoDeque *q)
{
  return &q->data[(q->head + q->len - 1) % q->cap];
}

static void
mono_deque_pop_front (MonoDeque *q)
{
  if (q->len == 0)
    return;

  q->head = (q->head + 1) % q->cap;
  q->len--;
}

static void
mono_deque_pop_back (MonoDeque *q)
{
  if (q->len > 0)
    q->len--;
}

static void
mono_deque_push_back (MonoDeque *q, uint64_t seq, double value)
{
  const size_t idx = (q->head + q->len) % q->cap;
  q->data[idx].seq = seq;
  q->data[idx].value = value;
  q->len++;
}

VirshHubRingBuffer *
virshhub_ring_buffer_new (size_t capacity)
{
  g_return_val_if_fail (capacity > 0, NULL);

  VirshHubRingBuffer *self = g_new0 (VirshHubRingBuffer, 1);
  self->samples = g_new0 (VirshHubSample, capacity);
  self->capacity = capacity;
  mono_deque_init (&self->min_q, capacity);
  mono_deque_init (&self->max_q, capacity);
  return self;
}

void
virshhub_ring_buffer_free (VirshHubRingBuffer *self)
{
  if (self == NULL)
    return;

  mono_deque_free (&self->min_q);
  mono_deque_free (&self->max_q);
  g_clear_pointer (&self->samples, g_free);
  g_free (self);
}

void
virshhub_ring_buffer_clear (VirshHubRingBuffer *self)
{
  g_return_if_fail (self != NULL);

  self->head = 0;
  self->count = 0;
  self->next_seq = 0;
  self->sum = 0.0;
  self->valid_count = 0;
  mono_deque_clear (&self->min_q);
  mono_deque_clear (&self->max_q);
}

void
virshhub_ring_buffer_push (VirshHubRingBuffer *self,
                          int64_t            ts_us,
                          double             value,
                          bool               valid)
{
  g_return_if_fail (self != NULL);

  const uint64_t seq = self->next_seq++;

  if (self->count == self->capacity)
    {
      const VirshHubSample *evicted = &self->samples[self->head];
      if (evicted->valid)
        {
          self->sum -= evicted->value;
          self->valid_count--;
        }

      self->head = (self->head + 1) % self->capacity;
    }
  else
    {
      self->count++;
    }

  const uint64_t oldest_seq = (seq + 1 >= self->capacity) ? (seq + 1 - self->capacity) : 0;

  while (self->min_q.len > 0 && mono_deque_front (&self->min_q)->seq < oldest_seq)
    mono_deque_pop_front (&self->min_q);

  while (self->max_q.len > 0 && mono_deque_front (&self->max_q)->seq < oldest_seq)
    mono_deque_pop_front (&self->max_q);

  const size_t write_idx = (self->head + self->count - 1) % self->capacity;
  self->samples[write_idx].ts_us = ts_us;
  self->samples[write_idx].value = value;
  self->samples[write_idx].valid = valid;

  if (valid)
    {
      self->sum += value;
      self->valid_count++;

      while (self->min_q.len > 0 && mono_deque_back (&self->min_q)->value >= value)
        mono_deque_pop_back (&self->min_q);
      mono_deque_push_back (&self->min_q, seq, value);

      while (self->max_q.len > 0 && mono_deque_back (&self->max_q)->value <= value)
        mono_deque_pop_back (&self->max_q);
      mono_deque_push_back (&self->max_q, seq, value);
    }
}

bool
virshhub_ring_buffer_get_stats (const VirshHubRingBuffer *self,
                               VirshHubTelemetryStats   *out_stats)
{
  g_return_val_if_fail (self != NULL && out_stats != NULL, false);

  memset (out_stats, 0, sizeof (*out_stats));
  out_stats->total_count = self->count;
  out_stats->valid_count = self->valid_count;

  if (self->valid_count == 0)
    return false;

  const size_t last_idx = (self->head + self->count - 1) % self->capacity;
  out_stats->has_current = self->samples[last_idx].valid;
  out_stats->current = self->samples[last_idx].valid ? self->samples[last_idx].value : 0.0;
  out_stats->minimum = mono_deque_front (&self->min_q)->value;
  out_stats->maximum = mono_deque_front (&self->max_q)->value;
  out_stats->average = self->sum / (double) self->valid_count;
  return true;
}

size_t
virshhub_ring_buffer_copy_samples (const VirshHubRingBuffer *self,
                                  VirshHubSample           *out_buf,
                                  size_t                   max_samples)
{
  g_return_val_if_fail (self != NULL && out_buf != NULL, 0);

  const size_t n = MIN (self->count, max_samples);
  for (size_t i = 0; i < n; i++)
    {
      const size_t idx = (self->head + i) % self->capacity;
      out_buf[i] = self->samples[idx];
    }

  return n;
}
