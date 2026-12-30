#!/usr/bin/env python3
"""Trains the face model from examples made in the pose tool.

    python train.py face_examples.json

Writes face_model.h (for the robot) and face_model.json (for the pose tool). Needs numpy.

The model learns how each example's pose differs from the hand-made rules. It is scored on
examples held out of training (5 rounds, a different fifth each time) and is only written
when it comes closer to them than the rules do.
"""
import argparse
import json
import sys
from pathlib import Path

try:
    import numpy as np
except ImportError:
    sys.exit("numpy is missing. Install it with:  python -m pip install numpy")

FORMAT = 1
INPUTS, OUTPUTS = 30, 28
BLINK = OUTPUTS - 1
MAX_HIDDEN = 64


def load(path):
    try:
        data = json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        sys.exit(f"Could not read {path}: {e}")
    if data.get("format") != FORMAT or len(data.get("inputs", [])) != INPUTS or len(data.get("outputs", [])) != OUTPUTS:
        sys.exit(f"{path} was made for another version of the pose tool.")
    ex = data["examples"]
    if len(ex) < 10:
        sys.exit(f"{path} has {len(ex)} examples. Make at least 10 to try this out, and 100 or more for real use.")
    x = np.array([e["inputs"] for e in ex], float)
    span = np.array(data["hi"], float) - np.array(data["lo"], float)
    y = (np.array([e["pose"] for e in ex], float) - np.array([e["rules"] for e in ex], float)) / span
    if x.shape != (len(ex), INPUTS) or y.shape != (len(ex), OUTPUTS) or not (np.isfinite(x).all() and np.isfinite(y).all()):
        sys.exit(f"{path} has a damaged example.")
    y[:, BLINK] = 0
    return x, y


def forward(p, x):
    w1, b1, w2, b2, w3, b3 = p
    a = np.tanh(x @ w1.T + b1)
    b = np.tanh(a @ w2.T + b2)
    return a, b, b @ w3.T + b3


def train(x, y, hidden, steps, rng):
    """Full-batch Adam with weight decay. Inputs are jittered a little so that nearby situations
    get nearby faces."""
    p = [rng.normal(0, INPUTS ** -0.5, (hidden, INPUTS)), np.zeros(hidden),
         rng.normal(0, hidden ** -0.5, (hidden, hidden)), np.zeros(hidden),
         np.zeros((OUTPUTS, hidden)), np.zeros(OUTPUTS)]
    m = [np.zeros_like(v) for v in p]
    s = [np.zeros_like(v) for v in p]
    for t in range(1, steps + 1):
        rate = 0.005 * 0.5 * (1 + np.cos(np.pi * t / steps))
        xx = x + rng.normal(0, 0.04, x.shape) * (x != 0)
        a, b, out = forward(p, xx)
        d3 = 2 * (out - y) / len(x)
        d2 = (d3 @ p[4]) * (1 - b * b)
        d1 = (d2 @ p[2]) * (1 - a * a)
        g = [d1.T @ xx, d1.sum(0), d2.T @ a, d2.sum(0), d3.T @ b, d3.sum(0)]
        for i in range(6):
            m[i] = 0.9 * m[i] + 0.1 * g[i]
            s[i] = 0.999 * s[i] + 0.001 * g[i] ** 2
            p[i] -= rate * (m[i] / (1 - 0.9 ** t) / (np.sqrt(s[i] / (1 - 0.999 ** t)) + 1e-8))
            if p[i].ndim == 2:
                p[i] *= 1 - rate * 0.05
    return p


def error(a):
    return float(np.sqrt((a[:, :BLINK] ** 2).mean()))


def c_float(v):
    s = f"{v:.7g}"
    return s + ("f" if any(c in s for c in ".e") else ".0f")


def write(p, hidden, folder):
    flat = np.concatenate([v.ravel() for v in p]).astype(np.float32)
    if not np.isfinite(flat).all():
        sys.exit("Training failed: the weights are not numbers.")
    lines = [", ".join(c_float(v) for v in flat[i:i + 8]) for i in range(0, len(flat), 8)]
    (folder / "face_model.h").write_text(
        "#pragma once\n// Written by tools/face-model/train.py. Do not edit; train again instead.\n"
        "#include <marionette/FaceModel.h>\n\n"
        f'static_assert(FaceModel::FORMAT == {FORMAT}, "face_model.h was made for another library version: train again");\n'
        f"static const float FACE_MODEL_WEIGHTS[] = {{\n    " + ",\n    ".join(lines) + "};\n"
        f"static const FaceModel faceModel(FACE_MODEL_WEIGHTS, {len(flat)}, {hidden});\n", encoding="utf-8")
    (folder / "face_model.json").write_text(
        json.dumps({"format": FORMAT, "hidden": hidden, "weights": [float(f"{v:.7g}") for v in flat]}), encoding="utf-8")
    return len(flat)


def main():
    a = argparse.ArgumentParser(description="Train the face model from pose tool examples.")
    a.add_argument("examples", help="face_examples.json from the pose tool")
    a.add_argument("--out", default=".", help="folder to write the model to (default: this one)")
    a.add_argument("--hidden", type=int, default=32, help="units in each hidden layer, up to 64 (default 32)")
    a.add_argument("--steps", type=int, default=1500, help="training steps (default 1500)")
    a.add_argument("--seed", type=int, default=1)
    a.add_argument("--force", action="store_true", help="write the model even if the rules did better")
    o = a.parse_args()
    if not 1 <= o.hidden <= MAX_HIDDEN:
        sys.exit(f"--hidden must be 1 to {MAX_HIDDEN}")

    x, y = load(o.examples)
    rng = np.random.default_rng(o.seed)
    order = rng.permutation(len(x))
    left = np.zeros_like(y)
    print(f"{len(x)} examples. Testing on examples kept out of training...")
    for k in range(5):
        test = order[k::5]
        fit = np.setdiff1d(order, test)
        left[test] = forward(train(x[fit], y[fit], o.hidden, o.steps, rng), x[test])[2] - y[test]
        print(f"  round {k + 1} of 5 done")
    rules, model = error(y), error(left)
    print(f"Average distance from your poses, in % of each slider's range:\n"
          f"  hand-made rules  {100 * rules:.2f}\n  trained model    {100 * model:.2f}")
    if rules == 0:
        sys.exit("Every example is the same as the rules, so there is nothing to learn. Change some poses first.")
    if model >= rules * 0.95:
        print("The model is not clearly better than the rules yet. Add more examples, above all of\n"
              "situations like the ones you already changed, so it can see a pattern.")
        if not o.force:
            sys.exit("No model written (use --force to write it anyway).")
    else:
        print(f"The model is {100 * (1 - model / rules):.0f}% closer to your poses than the rules.")
    folder = Path(o.out)
    folder.mkdir(parents=True, exist_ok=True)
    n = write(train(x, y, o.hidden, o.steps, rng), o.hidden, folder)
    print(f"Wrote face_model.h and face_model.json to {folder.resolve()} ({n} weights, {4 * n / 1024:.0f} KB on the robot).")


if __name__ == "__main__":
    main()
