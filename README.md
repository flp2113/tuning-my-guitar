# tuning-my-guitar

A command-line guitar tuner that captures live microphone audio and detects pitch in real time using a from-scratch implementation of the **YIN pitch detection algorithm**. Built in C++ with PortAudio for audio capture.

![Project Demo](media/tuning_my_guitar.gif)

This projects implements the algorithm itself, directly from the original YIN paper (de Cheveigné & Kawahara, *"YIN, a fundamental frequency estimator for speech and music"*, 2002).

## How it works
 
1. **Capture** — PortAudio opens a microphone stream and calls a real-time
   callback roughly every 512 samples (~11.6ms at 44.1kHz).
2. **Sliding window** — the callback shifts a 1024-sample history buffer and
   appends the newest samples, so YIN always analyzes the most recent
   window of audio, not just one raw callback chunk.
3. **Pitch detection (YIN)** — for each window:
   - **Difference function** — measures how different the signal is from a
     time-shifted copy of itself, for every candidate lag `tau`.
   - **Cumulative mean normalized difference** — rescales those differences
     relative to their running average, so the result isn't sensitive to
     volume.
   - **Absolute threshold** — scans from the shortest lag upward and picks
     the first dip below a threshold (0.15), walking to its local minimum.
     Picking the *first* valid dip (not the deepest one) avoids octave
     errors from harmonics.
   - **Parabolic interpolation** — fits a parabola through the winning lag
     and its two neighbors to refine the estimate to sub-sample precision,
     which is what gives cents-accurate tuning instead of a coarse guess.
4. **Frequency → note** — converts the detected frequency into a note name,
   octave, and cents offset from perfect pitch, using the 12-tone equal
   temperament formula referenced against A4 = 440 Hz.
5. **Display** — prints the note, a live tuning gauge, and a cents readout
   to the terminal, color-coded (green within 5 cents of true pitch, red
   otherwise), overwriting the same line so it feels like a live meter.


## Building
 
Requires PortAudio installed (`sudo apt-get install portaudio19-dev`)

