#include "bitmap.h"

static bool get(byte *, uint8_t);
static void set(byte *, uint8_t);
static void reset(byte *, uint8_t);

static bool get(byte *b, uint8_t bit_pos) {
  // Shifteo bit_pos veces y enmascaro con 1.
  // Eso devuelve el valor del bit en bit_pos.
  byte b_aux = *b;
  return (b_aux >> bit_pos) & 1;
}

static void set(byte *b, uint8_t bit_pos) {
  // No me toques el formato linter. gracias.
  *b |= (1 << bit_pos);
}

static void reset(byte *b, uint8_t bit_pos) {
  // NO LINTER, NO!!!
  *b &= ~(1 << bit_pos);
}

// CAREFUL WITH BIT_POS AND BITMAP SIZE!!

// gets value of the bit at pos
bool bitmap_get(byte *bitmap, size_t pos) {
  return get(&bitmap[pos / BITS], pos % BITS);
}

// Set bit at pos to 1
/**
 * bitmap_set sets a bit at a given position in the bitmap to 1.
 * @param bitmap. Pointer to the start of the bitmap.
 * @param pos. The bit to set.
 */
void bitmap_set(byte *bitmap, size_t pos) {
  set(&bitmap[pos / BITS], pos % BITS);
}

// Set bit at pos to 0
void bitmap_reset(byte *bitmap, size_t pos) {
  reset(&bitmap[pos / BITS], pos % BITS);
}

// Finds the first v value in bitmap after start
// size is the bitmap size in bytes

/**
 * bitmap_search
 * @param bitmap. Pointer to the start of the bitmap.
 * @param v. Value to search for (true / false).
 * @param start. From where in the bitmap to start searching.
 * @param size. Size in bytes of the bitmap.
 * @return The position of the first bit with 'v' value from 'start' to 'size'.
 */
size_t bitmap_search(byte *bitmap, bool v, size_t start, size_t size) {
  size_t i;
  for (i = start, size *= BITS; i < size; i++) {
    // get bit
    if (bitmap_get(bitmap, i) == v) {
      return i;
    }
  }
  return BITMAP_BIT_NOT_FOUND;
}

/** bitmap_search_seq searches a sequence of bits with value v in the bitmap.
 * @param bitmap. Pointer to the start of the bitmap.
 * @param v. Value to search for (true / false).
 * @param seq_size. Size of the sequence needed in amount of bits.
 * @param bitmap_size. Size of the bitmap in bytes.
 * @return the position of the first bith with 'v' value of the sequence.
 */
size_t bitmap_search_seq(byte *bitmap, bool v, size_t seq_size,
                         size_t bitmap_size) {
  size_t i = 0;
  for (i = 0, bitmap_size *= BITS; i < bitmap_size; i++) {
    if (bitmap_get(bitmap, i) == v) {
      size_t j = 0;
      for (j = 0; j < seq_size && i + j < bitmap_size; j++) {
        if (bitmap_get(bitmap, i + j) != v) {
          break;
        }
      }

      if (j == seq_size) {
        return i;
      }
    }
  }

  return BITMAP_BIT_NOT_FOUND;
}
