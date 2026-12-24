// Host stand-in for arduinoFFT 1.6: the calls the sketch makes. The tests
// check the e-stop and the sampling rate, not the spectrum.
#pragma once
#include <stdint.h>
#define FFT_FORWARD 0x01
#define FFT_WIN_TYP_HAMMING 0x01
inline double hostFftRate = 0; // the rate MajorPeak was given
class arduinoFFT
{
public:
    void DCRemoval(double *, uint16_t) {}
    void Windowing(double *, uint16_t, uint8_t, uint8_t) {}
    void Compute(double *, double *, uint16_t, uint8_t) {}
    void ComplexToMagnitude(double *, double *, uint16_t) {}
    double MajorPeak(double *, uint16_t, double rate) { hostFftRate = rate; return 0; }
};
