"""Pair the two sides' pictures and write what differs.

The port's pictures and the emulator's pair by a time warp over small grey
copies: the path through the table of their distances that costs least, kept
within a band of the diagonal. A step along the diagonal pairs two pictures;
a step aside is a picture one side showed and the other didn't, a load's or a
slow frame's. Each pair then measures at 320 by 240, and the stretches of
pairs past the threshold are the report's rows.
"""
import html
import json
import os

import numpy as np
from PIL import Image

SMALL = (32, 24)
# a pair's score is the share of 8 by 8 blocks whose mean colour is further
# apart than BLOCK_FAR, of 255; a stretch is pairs that score past NOTABLE
BLOCK_FAR = 28
NOTABLE = 0.12
# a shot's pixels differ past SHOT_FAR; a shot is listed past SHOT_NOTABLE
SHOT_FAR = 24
SHOT_NOTABLE = 0.005
NEAR = 3
BAND = 400
ASIDE = 6.0
# a picture in the middle of a move costs MOVING times that to leave alone: a
# side falls behind where it waits, holding a picture, or at a cut, and a
# stage's play runs picture for picture on both. a picture is in a move where
# it differs from the one before by STILL to CUT
MOVING = 8.0
STILL = 0.4
CUT = 30.0


def load_port(pictures, cache):
    if os.path.exists(cache):
        frames = np.load(cache)
        if len(frames) == len(pictures):
            return frames
    frames = np.empty((len(pictures), 240, 320, 3), dtype=np.uint8)
    for i, (_, _, path) in enumerate(pictures):
        frames[i] = np.asarray(Image.open(path).convert("RGB"))[::2, ::2]
    np.save(cache, frames)
    return frames


def lit(frames):
    """whether each picture is other than black, as the emulator's script
    tells it: a pixel with a channel of 16 or more"""
    return (frames.reshape(len(frames), -1) & 0xf0).any(axis=1)


def regroup(pairs, port_lit, emu_lit):
    """the warp's pairs, with the pictures it left alone on both sides at one
    place paired in their order: what the two showed there differed too much
    to pair, which is a difference and no load. black pictures stay alone"""
    out, at = [], 0
    while at < len(pairs):
        if pairs[at][0] is not None and pairs[at][1] is not None:
            out.append(pairs[at])
            at += 1
            continue
        end = at
        while end < len(pairs):
            if pairs[end][0] is None or pairs[end][1] is None:
                end += 1
                continue
            # a few pairs between two long stretches left alone are chance's:
            # the stretches are one
            ahead = end
            while ahead < len(pairs) and ahead - end <= 4 and None not in pairs[ahead]:
                ahead += 1
            alone = ahead
            while alone < len(pairs) and None in pairs[alone]:
                alone += 1
            if ahead - end > 4 or alone - ahead < 8 or end - at < 8:
                break
            end = alone
        ours = [i for i, j in pairs[at:end] if i is not None]
        theirs = [j for i, j in pairs[at:end] if j is not None]
        a = [i for i in ours if port_lit[i]]
        b = [j for j in theirs if emu_lit[j]]
        both = min(len(a), len(b))
        paired = dict(zip(a[:both], b[:both]))
        used = set(paired.values())
        # keep each side's order: the port's pictures as they came, each
        # emulator picture left alone before the pair that follows it
        rest = [j for j in theirs if j not in used]
        for i, j in [(i, paired.get(i)) for i in ours]:
            while j is not None and rest and rest[0] < j:
                out.append((None, rest.pop(0)))
            out.append((i, j))
        out.extend((None, j) for j in rest)
        at = end
    return out


def small(frames):
    """each picture as SMALL's grey means, with its colour's two axes at a
    quarter weight, so a hue that changed tells"""
    n = len(frames)
    blocks = frames.reshape(n, SMALL[1], 240 // SMALL[1], SMALL[0], 320 // SMALL[0], 3)
    means = blocks.mean(axis=(2, 4), dtype=np.float32)
    grey = means.mean(axis=3)
    return np.concatenate([
        grey.reshape(n, -1),
        (means[..., 0] - means[..., 2]).reshape(n, -1) * 0.25,
        (means[..., 1] - grey).reshape(n, -1) * 0.25,
    ], axis=1)


def aside(pictures):
    """what leaving each picture alone costs: ASIDE where it holds the picture
    before it or cuts from it, and MOVING times that in a move"""
    change = np.abs(np.diff(pictures, axis=0, prepend=pictures[:1])).mean(axis=1)
    return np.where((change < STILL) | (change > CUT), ASIDE, ASIDE * MOVING).astype(np.float32)


def warp(a, b, lean):
    """the pairs (i, j) of the cheapest path from a's first and b's first to
    their lasts, within BAND of the line j = i + lean. A picture left alone
    costs as aside() says"""
    n, m = len(a), len(b)
    alone_a, alone_b = aside(a), aside(b)
    far = np.float32(1e30)
    cost = np.full((n + 1, m + 1), far, dtype=np.float32)
    back = np.zeros((n + 1, m + 1), dtype=np.uint8)
    cost[0, 0] = 0
    # the first row and column: one side's pictures before the other's first
    slope = (m - lean) / max(n, 1)
    for i in range(n + 1):
        middle = int(lean + i * slope) if i else 0
        low, high = max(0, middle - BAND), min(m, middle + BAND)
        if i == 0:
            cost[0, 1:high + 1] = np.cumsum(alone_b[:high])
            back[0, 1:high + 1] = 2
            continue
        js = np.arange(max(low, 1), high + 1)
        if not len(js):
            continue
        distance = np.abs(a[i - 1][None, :] - b[js - 1]).mean(axis=1)
        diagonal = cost[i - 1, js - 1] + distance
        up = cost[i - 1, js] + alone_a[i - 1]
        best = np.minimum(diagonal, up)
        choice = np.where(diagonal <= up, 0, 1).astype(np.uint8)
        if low == 0:
            cost[i, 0] = cost[i - 1, 0] + alone_a[i - 1]
            back[i, 0] = 1
        # a step along b from the cell before, which the row finds in order
        row = cost[i]
        row[js] = best
        back[i, js] = choice
        for j in js:
            left = row[j - 1] + alone_b[j - 1]
            if left < row[j]:
                row[j] = left
                back[i, j] = 2
    pairs = []
    i, j = n, m
    while i > 0 or j > 0:
        step = back[i, j]
        if step == 0 and i > 0 and j > 0:
            pairs.append((i - 1, j - 1))
            i, j = i - 1, j - 1
        elif step == 1 and i > 0:
            pairs.append((i - 1, None))
            i -= 1
        else:
            pairs.append((None, j - 1))
            j -= 1
    return pairs[::-1]


def blocks_of(frame):
    return frame.reshape(30, 8, 40, 8, 3).mean(axis=(1, 3), dtype=np.float32)


def score(a, b):
    far = np.abs(blocks_of(a) - blocks_of(b)).max(axis=2) > BLOCK_FAR
    return float(far.mean()), far


def heat(a, b):
    """the two pictures' difference, each pixel's largest channel, as red on
    the port's picture in grey"""
    difference = np.abs(a.astype(np.int16) - b.astype(np.int16)).max(axis=2)
    grey = a.mean(axis=2) * 0.35
    out = np.dstack([grey, grey, grey])
    out[..., 0] = np.clip(grey + difference * 2.0, 0, 255)
    return out.astype(np.uint8)


def side(a, b, path):
    Image.fromarray(np.hstack([a, b, heat(a, b)])).save(path)


def stretches(flags, gap=4):
    """runs of set flags as (first, last), joined across gaps of GAP"""
    runs = []
    for i, flag in enumerate(flags):
        if not flag:
            continue
        if runs and i - runs[-1][1] <= gap:
            runs[-1][1] = i
        else:
            runs.append([i, i])
    return runs


def region_rows(a, b, regions):
    rows = []
    for name, x, y, w, h in regions:
        pa, pb = a[y:y + h, x:x + w], b[y:y + h, x:x + w]
        difference = np.abs(pa.astype(np.int16) - pb.astype(np.int16)).max(axis=2)
        rows.append({"region": name, "share": float((difference > SHOT_FAR).mean()),
                     "mean": float(difference.mean())})
    return rows


def shift_of(a, b, reach=6):
    """the whole pixels b lies from a, by the least mean difference"""
    best = (1e9, 0, 0)
    ga, gb = a.mean(axis=2), b.mean(axis=2)
    for dy in range(-reach, reach + 1):
        for dx in range(-reach, reach + 1):
            ya, yb = max(0, dy), max(0, -dy)
            xa, xb = max(0, dx), max(0, -dx)
            h, w = ga.shape[0] - abs(dy), ga.shape[1] - abs(dx)
            d = np.abs(ga[ya:ya + h:2, xa:xa + w:2] - gb[yb:yb + h:2, xb:xb + w:2]).mean()
            if d < best[0] - 1e-6:
                best = (d, dx, dy)
    return best[1], best[2]


def write(scenario, out, offset_used):
    import compare

    pictures = compare.port_pictures(os.path.join(out, "port", "pictures"))
    port = load_port(pictures, os.path.join(out, "port", "frames.npy"))
    emu = np.load(os.path.join(out, "emu", "frames.npy"))
    index = json.load(open(os.path.join(out, "emu", "index.json")))
    if not len(port) or not len(emu):
        raise SystemExit("compare: a side kept no pictures")
    lean = offset_used or 0
    port_lit, emu_lit = lit(port), lit(emu)
    pairs = regroup(warp(small(port), small(emu), lean), port_lit, emu_lit)
    shutil_dir = os.path.join(out, "diff")
    if os.path.isdir(shutil_dir):
        for name in os.listdir(shutil_dir):
            os.remove(os.path.join(shutil_dir, name))
    os.makedirs(shutil_dir, exist_ok=True)

    # the emulator's pictures before the port's first pair off: the offset
    first = next(((i, j) for i, j in pairs if i is not None and j is not None), (0, 0))
    scores, kinds = [], []
    for i, j in pairs:
        if i is None or j is None:
            scores.append(0.0)
            kinds.append("port" if j is None else "emu")
        else:
            # the least of the pictures a few either side, so an animation
            # a picture or two out of step is no difference
            scores.append(min(score(port[i], emu[k])[0]
                              for k in range(max(0, j - NEAR), min(len(emu), j + NEAR + 1))))
            kinds.append("pair")
    rows = []
    for a, b in stretches([s > NOTABLE for s in scores]):
        inside = [k for k in range(a, b + 1) if kinds[k] == "pair"]
        worst = max(inside, key=lambda k: scores[k])
        i, j = pairs[worst]
        name = f"diff-{pictures[i][0]:05d}.png"
        side(port[i], emu[j], os.path.join(shutil_dir, name))
        firsts = pairs[inside[0]], pairs[inside[-1]]
        rows.append({
            "kind": "picture",
            "port_pictures": [pictures[firsts[0][0]][0], pictures[firsts[1][0]][0]],
            "port_vsyncs": [pictures[firsts[0][0]][1], pictures[firsts[1][0]][1]],
            "emu_pictures": [index[firsts[0][1]][0], index[firsts[1][1]][0]],
            "pairs": len(inside),
            "worst": round(scores[worst], 3),
            "mean": round(float(np.mean([scores[k] for k in inside])), 3),
            "image": "diff/" + name,
        })
    # pictures one side showed alone, past a few in a row
    for kind in ("port", "emu"):
        for a, b in stretches([k == kind for k in kinds], gap=1):
            alone = [pairs[k][kind == "emu"] for k in range(a, b + 1) if kinds[k] == kind]
            count = len(alone)
            if count < 8:
                continue
            black = int(count - (port_lit if kind == "port" else emu_lit)[alone].sum())
            near = next((pairs[k] for k in range(a, -1, -1) if kinds[k] == "pair"), first)
            rows.append({
                "kind": "timing", "side": kind, "pictures": count, "black": black,
                "port_pictures": [pictures[near[0]][0]] * 2,
                "port_vsyncs": [pictures[near[0]][1]] * 2,
                "emu_pictures": [index[near[1]][0]] * 2,
            })
    rows.sort(key=lambda row: row["port_pictures"][0])

    shots = []
    port_shots, emu_shots = os.path.join(out, "port", "shots"), os.path.join(out, "emu", "shots")
    for name in sorted(os.listdir(port_shots)) if os.path.isdir(port_shots) else []:
        other = os.path.join(emu_shots, name)
        if not name.endswith(".png") or not os.path.exists(other):
            continue
        a = np.asarray(Image.open(os.path.join(port_shots, name)).convert("RGB"))
        b = np.asarray(Image.open(other).convert("RGB"))
        difference = np.abs(a.astype(np.int16) - b.astype(np.int16)).max(axis=2)
        image = "diff/shot-" + name
        side(a, b, os.path.join(out, image))
        dx, dy = shift_of(a, b)
        shots.append({
            "name": name[:-4], "share": round(float((difference > SHOT_FAR).mean()), 4),
            "mean": round(float(difference.mean()), 2), "shift": [dx, dy],
            "regions": region_rows(a, b, scenario.regions), "image": image,
            "notable": bool((difference > SHOT_FAR).mean() > SHOT_NOTABLE),
        })

    video(port, emu, pairs, scores, os.path.join(out, "side-by-side.mp4"))
    sheet(port, emu, pairs, os.path.join(out, "timeline.png"))
    clock_port, clock_emu = np.cumsum(port_lit), np.cumsum(emu_lit)
    result = {
        "scenario": scenario.name, "port_pictures": len(port), "emu_pictures": len(emu),
        "offset_used": offset_used, "offset_found": int(clock_emu[first[1]] - clock_port[first[0]]),
        "paired": kinds.count("pair"), "port_alone": kinds.count("port"),
        "emu_alone": kinds.count("emu"), "differences": rows, "shots": shots,
    }
    json.dump(result, open(os.path.join(out, "report.json"), "w"), indent=1)
    np.save(os.path.join(out, "pairs.npy"),
            np.array([(-1 if i is None else i, -1 if j is None else j) for i, j in pairs]))
    page(result, os.path.join(out, "report.html"))
    print(f"report: {len([r for r in rows if r['kind'] == 'picture'])} stretches differ, "
          f"{len([r for r in rows if r['kind'] == 'timing'])} of timing, "
          f"{sum(s['notable'] for s in shots)} of {len(shots)} shots differ; "
          f"offset found {result['offset_found']}; {os.path.join(out, 'report.html')}")
    return result


def sheet(port, emu, pairs, path, columns=12, rows=4):
    """the run at a glance: pairs at even steps, the port's picture above the
    emulator's"""
    picked = [pairs[k] for k in np.linspace(0, len(pairs) - 1, columns * rows).astype(int)]
    blank = np.zeros((120, 160, 3), dtype=np.uint8)
    bands = []
    for r in range(rows):
        part = picked[r * columns:(r + 1) * columns]
        bands.append(np.hstack([port[i][::2, ::2] if i is not None else blank for i, _ in part]))
        bands.append(np.hstack([emu[j][::2, ::2] if j is not None else blank for _, j in part]))
    Image.fromarray(np.vstack(bands)).save(path)


def video(port, emu, pairs, scores, path):
    try:
        import cv2
    except ImportError:
        return
    writer = cv2.VideoWriter(path, cv2.VideoWriter_fourcc(*"mp4v"), 30, (960, 240))
    blank = np.zeros((240, 320, 3), dtype=np.uint8)
    for (i, j), value in zip(pairs, scores):
        a = port[i] if i is not None else blank
        b = emu[j] if j is not None else blank
        third = heat(a, b) if i is not None and j is not None else blank
        frame = np.ascontiguousarray(np.hstack([a, b, third])[:, :, ::-1])
        cv2.putText(frame, f"port {'-' if i is None else i}", (4, 12),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.4, (255, 255, 255), 1)
        cv2.putText(frame, f"dc {'-' if j is None else j}", (324, 12),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.4, (255, 255, 255), 1)
        cv2.putText(frame, f"{value:.2f}", (644, 12), cv2.FONT_HERSHEY_SIMPLEX, 0.4,
                    (0, 0, 255) if value > NOTABLE else (255, 255, 255), 1)
        writer.write(frame)
    writer.release()


def embedded(out, image):
    """the image as a data URL, so the page stands alone"""
    import base64
    import io
    data = io.BytesIO()
    Image.open(os.path.join(out, image)).convert("RGB").save(data, "JPEG", quality=82)
    return "data:image/jpeg;base64," + base64.b64encode(data.getvalue()).decode()


def page(result, path):
    out_dir = os.path.dirname(path)
    src = lambda image: embedded(out_dir, image)
    out = [
        "<!doctype html><meta charset=utf-8><title>%s</title>" % html.escape(result["scenario"]),
        "<style>body{font:14px sans-serif;margin:24px;background:#111;color:#ddd}"
        "img{max-width:100%;image-rendering:pixelated}td,th{padding:4px 10px;text-align:left}"
        "h2{margin-top:32px}.n{color:#f77}</style>",
        "<h1>%s: port against Dreamcast</h1>" % html.escape(result["scenario"]),
        "<p>%d port pictures, %d emulator pictures; %d paired, %d the port's alone, "
        "%d the emulator's alone. Each image: port, Dreamcast, difference.</p>"
        "<p><a href='side-by-side.mp4'>side-by-side.mp4</a></p><img src='%s'>" % (
            result["port_pictures"], result["emu_pictures"], result["paired"],
            result["port_alone"], result["emu_alone"], src("timeline.png")),
    ]
    if result["shots"]:
        out.append("<h2>Shots</h2>")
        for shot in result["shots"]:
            out.append("<h3 class='%s'>%s: %.2f%% of pixels differ, mean %.2f, shift %s</h3>" % (
                "n" if shot["notable"] else "", html.escape(shot["name"]), shot["share"] * 100,
                shot["mean"], shot["shift"]))
            for region in shot["regions"]:
                out.append("<div>%s: %.2f%%, mean %.2f</div>" % (
                    html.escape(region["region"]), region["share"] * 100, region["mean"]))
            out.append("<img src='%s'>" % src(shot["image"]))
    out.append("<h2>Stretches that differ</h2>")
    for row in result["differences"]:
        if row["kind"] == "timing":
            out.append("<p>At port picture %d (vsync %d): %d pictures only the %s showed, "
                       "%d of them black.</p>" % (
                           row["port_pictures"][0], row["port_vsyncs"][0], row["pictures"],
                           "port" if row["side"] == "port" else "Dreamcast", row["black"]))
            continue
        out.append("<h3>Port pictures %d to %d (vsyncs %d to %d), Dreamcast pictures %d to %d: "
                   "worst %.0f%%, mean %.0f%%</h3><img src='%s'>" % (
                       row["port_pictures"][0], row["port_pictures"][1], row["port_vsyncs"][0],
                       row["port_vsyncs"][1], row["emu_pictures"][0], row["emu_pictures"][1],
                       row["worst"] * 100, row["mean"] * 100, src(row["image"])))
    open(path, "w", encoding="utf-8").write("\n".join(out))
