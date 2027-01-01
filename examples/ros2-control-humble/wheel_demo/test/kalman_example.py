"""Two scalar Gaussian updates. No process model or ROS dependency."""
from math import isclose


def correct(mean, variance, measurement, noise_variance):
    gain = variance / (variance + noise_variance)
    return mean + gain * (measurement - mean), (1 - gain) * variance


wheel = (0.65, 0.1**2)
gyro = (0.62, 0.02**2)
fused = correct(*wheel, *gyro)
duplicate = correct(*fused, *gyro)
assert isclose(fused[0], 0.6211538461538462)
assert isclose(fused[1], 1 / 2600)
assert duplicate[1] < fused[1]
print("once:", *fused)
print("duplicate:", *duplicate)
