"""Compare every C bin against an independent floating-point NumPy FFT."""
import subprocess
import numpy as np

n = np.arange(256)
rng = np.random.default_rng(42)

def tone(hz, amplitude):
    return np.rint(amplitude * np.sin(2*np.pi*hz*n/2048)).astype(int)

def run(frames):
    data = " ".join(map(str, np.array(frames).ravel()))
    result = subprocess.run(["./rotor"], input=data, text=True, check=True, capture_output=True)
    return np.array([list(map(int, line.split(","))) for line in result.stdout.splitlines()])

frames = [n*0, n*0+1250, tone(64, 800), tone(179, 1700),
          tone(80, 1250)+tone(160, 400)+900, (-1)**n * 32767,
          np.where(n == 12, -32768, 32767)]
frames.extend(rng.integers(-32768, 32768, size=(100, 256)))
result = run(frames)
x = np.array(frames)
centered = x - x.mean(axis=1, keepdims=True)
reference = abs(np.fft.rfft(centered * np.hanning(257)[:-1])) / 64
reference[:, [0, -1]] /= 2
err = abs(result[:, 4:] - reference)
rms_err = abs(result[:, 0] - np.sqrt((centered**2).mean(axis=1)))
print(f"{len(frames)} frames, {err.size} bins. Max error: {err.max():.3f} mg amplitude, {rms_err.max():.3f} mg RMS")
assert err.max() < 2 and rms_err.max() <= 1
assert list(result[:5, 1]) == [0, 0, 64, 176, 80]
assert result[2, 4+8] == 800
assert result[5, -1] == 32767
assert result[6, 3] == 1
# An alternating sequence has exact RMS, useful for testing the boundaries.
high, low, gap = [a * (-1)**n for a in (400, 300, 350)]
bad = np.where(n == 8, -32768, 0)
sequence = [high, high, bad, high, high, high, gap, low, gap, low, low]
assert list(run(sequence)[:, 2]) == [0,0,0,0,0,1,1,1,1,1,0]
for invalid in ["123", "x", "32768", "-32769", "0"*90]:
    assert subprocess.run(["./rotor"], input=invalid, text=True, capture_output=True).returncode == 1
print("Frequency, clipping, alarm transitions and invalid input checks passed.")
