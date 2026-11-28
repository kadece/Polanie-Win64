#pragma once
#include <stdint.h>
#include <stddef.h>

// Plays S3M modules with AdLib (OPL2) instruments through an emulated OPL3 chip.
class S3MAdlib {
public:
  S3MAdlib();
  ~S3MAdlib();
  static bool isAdlib(const uint8_t *data, size_t len);
  bool load(const uint8_t *data, size_t len, int rate);  // loops forever
  void render(int16_t *stereo, int frames);               // interleaved L/R
private:
  struct Impl;
  Impl *d;
  S3MAdlib(const S3MAdlib &);
  S3MAdlib &operator=(const S3MAdlib &);
};
