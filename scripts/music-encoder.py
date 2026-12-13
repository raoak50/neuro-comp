#!/usr/bin/env python3
"""
note_to_spikes.py

Converts a musical note (name or frequency) into Poisson spike trains
for a 32-neuron tonotopic input population, suitable for feeding into
an SNN input layer (e.g. lifNeuronLayer in a SystemVerilog testbench).

Encoding scheme:
    Each of the 32 neurons has a "preferred frequency," log-spaced
    across the piano range (A0 = 27.5 Hz to C8 = 4186 Hz). A neuron's
    firing rate is set by a Gaussian tuning curve centered on its
    preferred frequency, in log2(freq) space (i.e. octaves). The
    neuron whose preferred frequency is closest to the input note
    fires fastest; neighbors fire progressively less, and distant
    neurons barely fire at all. This is standard population/receptive-
    field coding for turning one scalar value into a spike population.

    Each neuron then generates an independent Poisson spike train at
    its assigned rate using the discrete-time approximation:
        P(spike in bin) = rate_hz * dt_s

Usage:
    python note_to_spikes.py --note A4 --duration 200 --dt 1 --max-rate 150
    python note_to_spikes.py --freq 440 --out spikes.mem --format hex
    python note_to_spikes.py --note C4 --format bin --out spikes_bin.mem
"""

import argparse
import re
import numpy as np

NUM_NEURONS = 32
FREQ_LOW = 27.5  # A0
FREQ_HIGH = 4186.0  # C8

NOTE_NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]


def note_to_freq(note: str) -> float:
    """Convert a note name like 'A4', 'C#3', or 'Eb5' to frequency in Hz."""
    match = re.match(r"^([A-Ga-g])(#|b)?(-?\d+)$", note.strip())
    if not match:
        raise ValueError(f"Could not parse note name: {note!r}")
    letter, accidental, octave = match.groups()
    letter = letter.upper()
    octave = int(octave)

    if accidental == "b":
        idx = (NOTE_NAMES.index(letter) - 1) % 12
        name = NOTE_NAMES[idx]
    elif accidental == "#":
        name = letter + "#"
    else:
        name = letter

    semitone = NOTE_NAMES.index(name)
    midi = (octave + 1) * 12 + semitone  # MIDI convention: A4 = 69 = 440 Hz
    freq = 440.0 * 2 ** ((midi - 69) / 12)
    return freq


def tuning_curve_rates(
    freq: float,
    max_rate: float,
    width_oct: float = 0.5,
    n_neurons: int = NUM_NEURONS,
    f_low: float = FREQ_LOW,
    f_high: float = FREQ_HIGH,
):
    """
    Return (rates_hz, preferred_freqs) for n_neurons whose preferred
    frequencies are log-spaced between f_low and f_high. Rate follows
    a Gaussian centered on the input frequency, measured in octaves.
    """
    log_low, log_high = np.log2(f_low), np.log2(f_high)
    preferred_log_freqs = np.linspace(log_low, log_high, n_neurons)
    input_log_freq = np.log2(freq)
    distances_oct = preferred_log_freqs - input_log_freq
    rates = max_rate * np.exp(-(distances_oct**2) / (2 * width_oct**2))
    preferred_freqs = 2**preferred_log_freqs
    return rates, preferred_freqs


def generate_poisson_spikes(
    rates_hz: np.ndarray, duration_ms: float, dt_ms: float, rng: np.random.Generator
):
    """
    Generate a binary spike raster of shape (n_steps, n_neurons).
    Each bin's spike probability is rate_hz * dt_s (valid as long as
    rate_hz * dt_s stays well under 1 -- shrink dt if it doesn't).
    """
    n_steps = int(round(duration_ms / dt_ms))
    dt_s = dt_ms / 1000.0
    p_spike = rates_hz * dt_s

    if np.any(p_spike > 0.3):
        print(
            f"Warning: max per-bin spike probability is {p_spike.max():.2f}. "
            f"Use a smaller --dt to keep this well under 1 for the Poisson "
            f"approximation to hold."
        )

    rand_vals = rng.random((n_steps, len(rates_hz)))
    spikes = (rand_vals < p_spike[np.newaxis, :]).astype(np.uint8)
    return spikes


def write_mem_hex(spikes: np.ndarray, path: str):
    """One 32-bit hex word per line ($readmemh). Neuron 0 = bit 0 (LSB)."""
    with open(path, "w") as f:
        for row in spikes:
            word = 0
            for i, bit in enumerate(row):
                word |= int(bit) << i
            f.write(f"{word:08X}\n")


def write_mem_bin(spikes: np.ndarray, path: str):
    """One 32-bit binary word per line ($readmemb). MSB = neuron31."""
    with open(path, "w") as f:
        for row in spikes:
            bits = "".join(str(int(b)) for b in row[::-1])
            f.write(bits + "\n")


def write_csv(spikes: np.ndarray, path: str):
    header = ",".join(f"n{i}" for i in range(spikes.shape[1]))
    np.savetxt(path, spikes, fmt="%d", delimiter=",", header=header, comments="")


def main():
    parser = argparse.ArgumentParser(
        description="Convert a musical note to Poisson spike trains for 32 input neurons."
    )
    src = parser.add_mutually_exclusive_group(required=True)
    src.add_argument("--note", type=str, help="Note name, e.g. A4, C#3, Eb5")
    src.add_argument("--freq", type=float, help="Frequency in Hz")
    parser.add_argument(
        "--duration", type=float, default=200.0, help="Duration in ms (default 200)"
    )
    parser.add_argument(
        "--dt", type=float, default=1.0, help="Time bin size in ms (default 1)"
    )
    parser.add_argument(
        "--max-rate",
        type=float,
        default=150.0,
        help="Peak firing rate in Hz for the best-tuned neuron (default 150)",
    )
    parser.add_argument(
        "--width-oct",
        type=float,
        default=0.5,
        help="Tuning curve width in octaves (default 0.5)",
    )
    parser.add_argument(
        "--seed", type=int, default=None, help="Random seed for reproducibility"
    )
    parser.add_argument(
        "--out", type=str, default="spikes.hex", help="Output file path"
    )
    parser.add_argument(
        "--format",
        choices=["hex", "bin", "csv"],
        default="hex",
        help="Output format: hex ($readmemh), bin ($readmemb), or csv",
    )
    args = parser.parse_args()

    freq = note_to_freq(args.note) if args.note else args.freq
    rng = np.random.default_rng(args.seed)

    rates, preferred_freqs = tuning_curve_rates(freq, args.max_rate, args.width_oct)
    spikes = generate_poisson_spikes(rates, args.duration, args.dt, rng)

    if args.format == "hex":
        write_mem_hex(spikes, args.out)
    elif args.format == "bin":
        write_mem_bin(spikes, args.out)
    else:
        write_csv(spikes, args.out)

    best_neuron = int(np.argmax(rates))
    print(f"Input note: {args.note or ''} -> {freq:.2f} Hz")
    print(
        f"Best-matching neuron: {best_neuron} (preferred freq {preferred_freqs[best_neuron]:.1f} Hz, "
        f"rate {rates[best_neuron]:.1f} Hz)"
    )
    print(
        f"Simulated {spikes.shape[0]} time steps of {args.dt} ms ({args.duration} ms total)"
    )
    print(f"Total spikes across all 32 neurons: {int(spikes.sum())}")
    print(f"Wrote {args.format} spike file to: {args.out}")


if __name__ == "__main__":
    main()
