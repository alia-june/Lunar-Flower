#!/usr/bin/env python3
"""Measure numerical heading encoding only, not real scene angular accuracy."""
import json
import math
import struct
from pathlib import Path

def half(value):
    return struct.unpack('<e', struct.pack('<e', value))[0]

def error(x, y, dx, dy):
    return abs(math.degrees(math.atan2(x*dy-y*dx, x*dx+y*dy)))

worst_half = 0.0
worst_rgb8 = 0.0
total = 36000
for index in range(total):
    angle = math.tau * index / total
    x, y = math.cos(angle), math.sin(angle)
    hx, hy = half(x), half(y)
    worst_half = max(worst_half, error(x, y, hx, hy))
    # Hypothetical linear 8-bit capture after signed-vector storage.
    # Actual color-space transforms and display formats are not assumed.
    r, g = round((hx*.5+.5)*255), round((hy*.5+.5)*255)
    worst_rgb8 = max(worst_rgb8, error(x, y, r*2/255-1, g*2/255-1))

assert worst_half < .03
assert worst_rgb8 < .36
record = {
    'status': 'PASS_NUMERICAL_ENCODING_ONLY',
    'angular_samples': total,
    'max_half_float_vector_roundtrip_error_deg': worst_half,
    'max_hypothetical_linear_RGB8_roundtrip_error_deg': worst_rgb8,
    'gpu_color_space_or_visual_accuracy': 'NOT_ESTABLISHED'
}
root = Path(__file__).resolve().parents[1]
(root/'evidence/ANGULAR_ENCODING.json').write_text(json.dumps(record, indent=2)+'\n')
print(json.dumps(record, indent=2))
