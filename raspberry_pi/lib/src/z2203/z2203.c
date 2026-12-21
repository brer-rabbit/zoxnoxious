/* Copyright 2026 Kyle Farrell
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you
 * may not use this file except in compliance with the License.  You may
 * obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <assert.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "zcard_plugin.h"

#define SPI_MODE 0
// Queue size _must_ be a power of 2 for the bitwise operations
#define YM2203_QUEUE_SIZE 512
#define YM2203_QUEUE_MASK (YM2203_QUEUE_SIZE - 1)
static_assert((YM2203_QUEUE_SIZE & (YM2203_QUEUE_SIZE - 1)) == 0,
              "YM2203_QUEUE_SIZE must be a power of 2");

#define Z2203_SYSEX_HEADER_LEN 4
#define Z2203_SYSEX_OVERHEAD (Z2203_SYSEX_HEADER_LEN + 1)
#define SYSEX7_GROUP_DATA_BYTES  7
#define SYSEX7_GROUP_SIZE (SYSEX7_GROUP_DATA_BYTES + 1)

static const int spi_channel_cs0 = 0;
static const int spi_channel_cs1 = 1;
static const uint32_t spi_ym2203_write_address_wait = 3; // delay after address writes
static const uint32_t spi_ym2203_write_data_wait = 25; // delay after data writes

// ym2203 register write modeled as address & value
struct ym2203_write {
  uint8_t address;
  uint8_t value;
};

struct ym2203_queue {
  struct ym2203_write entries[YM2203_QUEUE_SIZE];
  _Atomic unsigned int head;
  _Atomic unsigned int tail;
};

struct ym2203_zcard {
  struct zhost *zhost;
  int slot;

  struct ym2203_queue queue;

  unsigned int test_counter;
  uint8_t ioa_value; // I/O A register on YM2203
  uint8_t key_on_off;
};

static void ym2203_queue_init(struct ym2203_queue *q);
static bool ym2203_queue_pop(struct ym2203_queue *q, struct ym2203_write *write);
static int process_bulk_register_write(struct ym2203_zcard *card, const uint8_t *midi_message, size_t size);
static int ym2203_write_register(struct ym2203_zcard *card, uint8_t address, uint8_t value);


void *init_zcard(struct zhost *zhost, int slot) {
    struct ym2203_zcard *zcard = calloc(1, sizeof(struct ym2203_zcard));
    if (!zcard) {
      return NULL;
    }

    zcard->zhost = zhost;
    zcard->slot = slot;

    ym2203_queue_init(&zcard->queue);

    zcard->test_counter = 0;
    zcard->ioa_value = 0xff;
    zcard->key_on_off = 0x10;


    /* Prescaler: FM /6, SSG /4 */
    ym2203_write_register(zcard, 0x2D, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* Normal CH3 mode, disable timers and reset timer flags */
    ym2203_write_register(zcard, 0x27, 0x30);
    gpioDelay(spi_ym2203_write_data_wait);

    /* SSG mixer: ports A and B output, disable all tone and noise */
    ym2203_write_register(zcard, 0x07, 0xFF);
    gpioDelay(spi_ym2203_write_data_wait);

    /* SSG Channel A: fixed volume = 0 */
    ym2203_write_register(zcard, 0x08, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* SSG Channel B: fixed volume = 0 */
    ym2203_write_register(zcard, 0x09, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* SSG Channel C: fixed volume = 0 */
    ym2203_write_register(zcard, 0x0A, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* FM CH1: key off all operators */
    ym2203_write_register(zcard, 0x28, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* FM CH2: key off all operators */
    ym2203_write_register(zcard, 0x28, 0x01);
    gpioDelay(spi_ym2203_write_data_wait);

    /* FM CH3: key off all operators */
    ym2203_write_register(zcard, 0x28, 0x02);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: detune = 0, frequency multiplier = 1 */
    ym2203_write_register(zcard, 0x30, 0x01);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: total level = 16, approximately -12 dB */
    ym2203_write_register(zcard, 0x40, 0x10);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: key scale = 0, attack rate = 31 (fastest) */
    ym2203_write_register(zcard, 0x50, 0x1F);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: decay rate = 0, hold peak amplitude */
    ym2203_write_register(zcard, 0x60, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: sustain rate = 0, sustain indefinitely */
    ym2203_write_register(zcard, 0x70, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: sustain level = 0, release rate = 15 (fastest) */
    ym2203_write_register(zcard, 0x80, 0x0F);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP1: disable SSG-EG envelope mode */
    ym2203_write_register(zcard, 0x90, 0x00);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP2: maximum attenuation */
    ym2203_write_register(zcard, 0x48, 0x7F);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP3: maximum attenuation */
    ym2203_write_register(zcard, 0x44, 0x7F);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1 OP4: maximum attenuation */
    ym2203_write_register(zcard, 0x4C, 0x7F);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1: feedback = 0, algorithm = 7 (four independent carriers) */
    ym2203_write_register(zcard, 0xB0, 0x07);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1: block = 4, F-number high bits = 0x04 */
    ym2203_write_register(zcard, 0xA4, 0x24);
    gpioDelay(spi_ym2203_write_data_wait);

    /* CH1: F-number low byte = 0x88, approximately A4 (440 Hz) */
    ym2203_write_register(zcard, 0xA0, 0x88);
    gpioDelay(spi_ym2203_write_data_wait);

    /* TEST/DEBUG: CH1 key on OP1 only */
    ym2203_write_register(zcard, 0x28, 0x10);
    gpioDelay(spi_ym2203_write_data_wait);

    return zcard;
}


void free_zcard(void *zcard_plugin) {
  struct ym2203_zcard *z2203 = (struct ym2203_zcard*)zcard_plugin;

  if (z2203) {
    free(z2203);
  }
}


char* get_plugin_name() {
  return "Zoxnoxious 2203";
}


struct zcard_properties* get_zcard_properties() {
  struct zcard_properties *props = (struct zcard_properties*) malloc(sizeof(struct zcard_properties));
  props->num_channels = 0;
  props->spi_mode = SPI_MODE;
  return props;
}


int process_samples(void *zcard_plugin, const int16_t *samples) {
  struct ym2203_zcard *card = zcard_plugin;
  struct ym2203_write entry;

  if (ym2203_queue_pop(&card->queue, &entry)) {
    INFO("z2203: process samples pop address 0x%X data 0x%X", entry.address, entry.value);
    ym2203_write_register(card, entry.address, entry.value);
    // return the number of SPI transactions
    return 4;
  }

  return 0;
}


// process_midi
//
// read message containing address, value combinations.  Enqueue in a
// thread safe manner: this is the single producer, with process_samples()
// being the single consumer.
// The message data needs to decode 8-bit data from the 7-bit stream.
// packing format discussed: each group begins with a 7-bit MSB mask
// followed by up to seven low-7-bit data bytes. Bit 0 of the mask
// corresponds to the first data byte, bit 1 to the second, and so
// forth.

int process_midi(void *zcard_plugin, const uint8_t *midi_message, size_t size) {
  struct ym2203_zcard *card = zcard_plugin;

  // Header bytes 0-2 have already been checked by the MIDI dispatcher.
  // Byte 3 is the Z2203 command; the final byte terminates the SysEx.
  if (!card || !midi_message || size < Z2203_SYSEX_HEADER_LEN) {
    return -EINVAL;
  }

  switch (midi_message[3]) {
  case 0x00:
    return process_bulk_register_write(card, midi_message, size);
  default:
    return -EINVAL;
  }
}


int process_midi_program_change(void *zcard_plugin, uint8_t program_number) {
  return 0;
}



int tunereq_save_state(void *zcard_plugin) {
  return 0;
}

tune_status_t tunereq_set_point(void *zcard_plugin) {
  return TUNE_COMPLETE_SUCCESS;
}

tune_status_t tunereq_measurement(void *zcard_plugin, struct tuning_measurement *tuning_measurement) {
  return TUNE_COMPLETE_SUCCESS;
}

int tunereq_restore_state(void *zcard_plugin) {
  return 0;
}

// ----------------
// static functions


static void ym2203_queue_init(struct ym2203_queue *q) {
  atomic_init(&q->head, 0);
  atomic_init(&q->tail, 0);
}


#if 0
// no longer needed-- bulk handler writes directly and publishes head
static bool ym2203_queue_push(struct ym2203_queue *q, uint8_t address, uint8_t value) {
  unsigned int head = atomic_load_explicit(&q->head, memory_order_relaxed);
  unsigned int next = (head + 1) & YM2203_QUEUE_MASK;
  unsigned int tail = atomic_load_explicit(&q->tail, memory_order_acquire);

  if (next == tail) {
    return false; /* queue full */
  }

  q->entries[head].address = address;
  q->entries[head].value   = value;

  atomic_store_explicit(&q->head, next, memory_order_release);
  return true;
}
#endif


static int process_bulk_register_write(struct ym2203_zcard *card, const uint8_t *midi_message, size_t size) {
  struct ym2203_queue *q;
  size_t encoded_size, decoded_size, packing_group_count, write_count;
  size_t encoded_pos, decoded_pos;
  unsigned int head, tail;
  uint8_t address = 0;


  // size must be at least 8 bytes:
  // sysex, manufacturer, card slot, command, MSB mask byte, *two* values, end sysex
  if (size < Z2203_SYSEX_OVERHEAD + 3) {
    return -EINVAL;
  }

  // Message content: groups of 8 bytes.  Each group contains one MSB
  // mask followed by 1-7 low-7-bit bytes.  The decoded bytes
  // alternate register address, register value.
  encoded_size = size - Z2203_SYSEX_OVERHEAD; // accounts for header/command, final F7
  packing_group_count = encoded_size / SYSEX7_GROUP_SIZE +
    (encoded_size % SYSEX7_GROUP_SIZE != 0);
  decoded_size = encoded_size - packing_group_count;

  if (encoded_size % SYSEX7_GROUP_SIZE == 1 ||
      decoded_size == 0 || decoded_size % 2 != 0) {
    return -EINVAL;  // Incomplete group or unmatched address/value.
  }

  write_count = decoded_size / 2;
  if (write_count > YM2203_QUEUE_MASK) {
    return -EMSGSIZE; // this message could never fit, do not retry
  }

  q = &card->queue;
  head = atomic_load_explicit(&q->head, memory_order_relaxed);
  tail = atomic_load_explicit(&q->tail, memory_order_acquire);

  // Check for available space: one slot is reserved to distinguish full from empty
  // It is less than queue size, so it may fit on retry
  if (write_count > ((tail - head - 1) & YM2203_QUEUE_MASK)) {
    return -ENOSPC;
  }

  // Write into the reserved, unpublished slots. Publish the head once,
  // after the entire message has been successfully decoded
  encoded_pos = 4;
  decoded_pos = 0;
  while (decoded_pos < decoded_size) {
    uint8_t msb_mask = midi_message[encoded_pos++];
    size_t group_data_size = decoded_size - decoded_pos;

    if (group_data_size > SYSEX7_GROUP_DATA_BYTES) {
      group_data_size = SYSEX7_GROUP_DATA_BYTES;
    }
    if ((msb_mask & 0x80) || (msb_mask >> group_data_size)) {
      return -EINVAL;
    }

    for (size_t bit_index = 0; bit_index < group_data_size; ++bit_index) {
      uint8_t low7_bits = midi_message[encoded_pos++];
      uint8_t decoded_byte;

      if (low7_bits & 0x80) {
        return -EINVAL;
      }
      decoded_byte = low7_bits | (((msb_mask >> bit_index) & 1u) << 7);

      if ((decoded_pos & 1u) == 0) {
        address = decoded_byte;
      } else {
        INFO("z2203: enqueue address 0x%X data 0x%X", address, decoded_byte);
        q->entries[head].address = address;
        q->entries[head].value = decoded_byte;
        head = (head + 1) & YM2203_QUEUE_MASK;
      }
      ++decoded_pos;
    }
  }

  atomic_store_explicit(&q->head, head, memory_order_release);
  return 0;
}


static bool ym2203_queue_pop(struct ym2203_queue *q, struct ym2203_write *write) {
  unsigned int tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
  unsigned int head = atomic_load_explicit(&q->head, memory_order_acquire);

  if (tail == head) {
    return false; /* queue empty */
  }

  *write = q->entries[tail];

  unsigned int next = (tail + 1) & YM2203_QUEUE_MASK;

  atomic_store_explicit(&q->tail, next, memory_order_release);
  return true;
}


// write the 8-bit value to the register at address
static int ym2203_write_register(struct ym2203_zcard *card, uint8_t address, uint8_t value) {
  unsigned int spi_channel_a0, spi_channel_data;
  uint8_t a0_low = 0x00, a0_high = 0x80;

  a0_high = a0_high | ((value & 0x02) >> 1); // U7 QA LED mirrors IOA1

  spi_channel_a0 = set_spi_interface(card->zhost, spi_channel_cs0, SPI_MODE, card->slot);
  spi_channel_data = set_spi_interface(card->zhost, spi_channel_cs1, SPI_MODE, card->slot);
  // SPI write A0 low via CS0
  // SPI write address via CVS1
  // delay 3 microseoncds
  // SPI write A0 high via CS0
  // SPI write data via CVS1
  spiWrite(spi_channel_a0, (char*) &a0_low, 1);
  spiWrite(spi_channel_data, (char*) &address, 1);
   
  gpioDelay(spi_ym2203_write_address_wait);

  spiWrite(spi_channel_a0, (char*) &a0_high, 1);
  spiWrite(spi_channel_data, (char*) &value, 1);

  return 0;
}
