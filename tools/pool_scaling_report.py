#!/usr/bin/env python3
"""Summarize pool_scaling eval JSON (docs/POOL.md scaling section).

Usage: pool_scaling_report.py <results.json>

Prints markdown tables: in-pool cross-artist curve with raw/coded
charging and break-even durations, composition replicates,
same-artist and same-album slices, and leave-one-out gross saving
vs equal-size other-artist control with paired per-track
differences and cluster-bootstrap 95% intervals (clusters:
performer for cross/artist, album for album; fixed seed).
Duration projections hold gross % constant and scale the fixed
overhead by 3/duration -- labelled projections, not measurements.
"""
import json
import random
import sys


def pct(x):
    return f"{x:+.4f}%"


def variant(cell, label):
    return cell["variants"][label]


def curve(data):
    print("## In-pool cross-artist curve (3 s crops, exact admission)\n")
    print("| N | standalone MB | K1-a1000 gross/charged-raw | "
          "K2-a100 gross | K2-a1000 gross/charged-raw/charged-coded | "
          "K2-a10000 gross | K2-a100000 gross | K3-a1000 gross | "
          "hier gross/charged-raw |")
    print("|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for n in [1, 5, 10, 25, 50, 75, 100, 141]:
        cell = data["inpool_cross"][f"cross{n}"]
        k1 = variant(cell, "K1-a1000")
        k2 = variant(cell, "K2-a1000")
        hier = variant(cell, "hier-K1a100+K2a1000")
        print(
            f"| {n} | {cell['standalone_bits']/8e6:.2f} "
            f"| {pct(k1['gross_pct'])}/{pct(k1['charged_raw_pct'])} "
            f"| {pct(variant(cell,'K2-a100')['gross_pct'])} "
            f"| {pct(k2['gross_pct'])}/{pct(k2['charged_raw_pct'])}/"
            f"{pct(k2['charged_coded_pct'])} "
            f"| {pct(variant(cell,'K2-a10000')['gross_pct'])} "
            f"| {pct(variant(cell,'K2-a100000')['gross_pct'])} "
            f"| {pct(variant(cell,'K3-a1000')['gross_pct'])} "
            f"| {pct(hier['gross_pct'])}/{pct(hier['charged_raw_pct'])} |"
        )
    print("\nK2-a1000 detail: coded table bytes, forced (no admission) "
          "gross, leaf wins, break-even duration at gross held "
          "constant, charged projection at 20 s / 210 s:\n")
    print("| N | coded table B | forced gross | leaf wins | "
          "break-even s (raw/coded) | charged proj 20 s raw/coded | "
          "charged proj 210 s raw/coded |")
    print("|---:|---:|---:|---:|---:|---:|---:|")
    for n in [1, 5, 10, 25, 50, 75, 100, 141]:
        cell = data["inpool_cross"][f"cross{n}"]
        k2 = variant(cell, "K2-a1000")
        gross = k2["gross_pct"]
        oh_raw_pct = gross - k2["charged_raw_pct"]
        oh_coded_pct = gross - k2["charged_coded_pct"]

        def proj(oh_pct, dur):
            return gross - oh_pct * 3.0 / dur

        def breakeven(oh_pct):
            return 3.0 * oh_pct / gross if gross > 0 else float("inf")

        print(
            f"| {n} | {k2['coded_table_bytes']} "
            f"| {pct(k2['forced_gross_pct'])} "
            f"| {k2['leaf_wins']}/{k2['leaves']} "
            f"| {breakeven(oh_raw_pct):.1f}/{breakeven(oh_coded_pct):.1f} "
            f"| {pct(proj(oh_raw_pct,20))}/{pct(proj(oh_coded_pct,20))} "
            f"| {pct(proj(oh_raw_pct,210))}/{pct(proj(oh_coded_pct,210))} |"
        )
    print("\nComposition replicates (hash-shuffled performer order):\n")
    for name, cell in data["inpool_cross_replicates"].items():
        k2 = variant(cell, "K2-a1000")
        print(f"- {name}: K2-a1000 gross {pct(k2['gross_pct'])}, "
              f"charged-raw {pct(k2['charged_raw_pct'])}, "
              f"charged-coded {pct(k2['charged_coded_pct'])}")


def slices(data):
    print("\n## In-pool same-artist pools (performers >=5)\n")
    print("| performer | N | K1-a1000 gross/charged-raw | "
          "K2-a1000 gross/charged-raw/charged-coded | hier gross |")
    print("|---|---:|---:|---:|---:|")
    for perf, cell in data["inpool_same_artist"].items():
        k1 = variant(cell, "K1-a1000")
        k2 = variant(cell, "K2-a1000")
        hier = variant(cell, "hier-K1a100+K2a1000")
        print(f"| {perf} | {cell['n']} "
              f"| {pct(k1['gross_pct'])}/{pct(k1['charged_raw_pct'])} "
              f"| {pct(k2['gross_pct'])}/{pct(k2['charged_raw_pct'])}/"
              f"{pct(k2['charged_coded_pct'])} "
              f"| {pct(hier['gross_pct'])} |")
    agg = data["inpool_same_album"]["aggregate"]
    print(f"\n## In-pool same-album aggregate "
          f"({agg['n_albums']} albums, {agg['n_tracks']} tracks, "
          f"each album charged its own table+container)\n")
    for label, v in agg["variants"].items():
        print(f"- {label}: gross {pct(v['gross_pct'])}, "
              f"charged-raw {pct(v['charged_raw_pct'])}, "
              f"charged-coded {pct(v['charged_coded_pct'])}")
    per = []
    for album, cell in data["inpool_same_album"]["albums"].items():
        per.append((variant(cell, "K2-a1000")["gross_pct"], album,
                    cell["n"]))
    per.sort()
    print("\nPer-album K2-a1000 gross range: "
          f"{pct(per[0][0])} ({per[0][1]}, n={per[0][2]}) .. "
          f"{pct(per[-1][0])} ({per[-1][1]}, n={per[-1][2]}); "
          f"median {pct(per[len(per)//2][0])}")


def cluster_bootstrap_ci(diffs, clusters, seed=20261218, reps=4000):
    """95% CI for sum(diffs) resampling whole clusters."""
    by_cluster = {}
    for d, c in zip(diffs, clusters):
        by_cluster.setdefault(c, []).append(d)
    groups = list(by_cluster.values())
    rng = random.Random(seed)
    sums = []
    for _ in range(reps):
        total = 0.0
        for _ in groups:
            total += sum(rng.choice(groups))
        sums.append(total)
    sums.sort()
    return sums[int(0.025 * reps)], sums[int(0.975 * reps)]


def loo(data):
    tracks = {t["stem"]: t for t in data["tracks"]}
    for name, cluster_key in [("cross50", "performer"),
                              ("cross100", "performer"),
                              ("same_artist", "performer"),
                              ("same_album", "album")]:
        cell = data["loo"][name]
        standalone = cell["standalone_bits"]
        clusters = [tracks[s][cluster_key] for s in cell["held"]]
        print(f"\n## LOO {name} (held {cell['n_held']}, "
              f"standalone {standalone/8e6:.2f} MB, gross %)\n")
        kinds = []
        for v in cell["variants"].values():
            for k in v:
                if k not in kinds:
                    kinds.append(k)
        order = ["loo", "control", "control_artist", "control_other",
                 "generic"]
        kinds.sort(key=lambda k: order.index(k) if k in order else 9)
        print("| variant | " + " | ".join(kinds) +
              " | paired loo-control pp [95% cluster CI], track wins |")
        print("|---|" + "---:|" * len(kinds) + "---|")
        control_kind = ("control" if "control" in kinds
                        else "control_other")
        for label, v in cell["variants"].items():
            row = [label]
            for k in kinds:
                row.append(pct(v[k]["gross_pct"]) if k in v else "-")
            if "loo" in v and control_kind in v:
                diffs = [a - b for a, b in zip(
                    v["loo"]["per_track_saving_bits"],
                    v[control_kind]["per_track_saving_bits"])]
                lo, hi = cluster_bootstrap_ci(diffs, clusters)
                wins = sum(1 for d in diffs if d > 0)
                row.append(
                    f"{100*sum(diffs)/standalone:+.4f}pp "
                    f"[{100*lo/standalone:+.4f}, "
                    f"{100*hi/standalone:+.4f}], {wins}/{len(diffs)}")
            else:
                row.append("-")
            print("| " + " | ".join(row) + " |")
        if name == "same_album":
            # control_artist exists only where enough same-artist
            # different-album tracks exist; report that subset with
            # its own denominator (the table above divides by all
            # 80 held tracks, understating control_artist).
            from collections import defaultdict

            by_album = defaultdict(list)
            by_perf = defaultdict(list)
            for t in data["tracks"]:
                by_album[t["album"]].append(t)
                by_perf[t["performer"]].append(t)
            subset = []
            for stem in cell["held"]:
                t = tracks[stem]
                album_train = len(by_album[t["album"]]) - 1
                artist_pool = len(
                    [x for x in by_perf[t["performer"]]
                     if x["album"] != t["album"]])
                subset.append(artist_pool >= album_train)
            sub_standalone = sum(
                tracks[s]["standalone_bits"]
                for s, ok in zip(cell["held"], subset) if ok)
            print(f"\ncontrol_artist subset: {sum(subset)}/"
                  f"{len(subset)} held tracks, standalone "
                  f"{sub_standalone/8e6:.2f} MB; gross % on subset:\n")
            for label, v in cell["variants"].items():
                if "control_artist" not in v:
                    continue
                parts = []
                for kind in ["loo", "control_artist",
                             "control_other", "generic"]:
                    bits = sum(
                        x for x, ok in zip(
                            v[kind]["per_track_saving_bits"], subset)
                        if ok)
                    parts.append(f"{kind} {pct(100*bits/sub_standalone)}")
                diffs = [
                    a - b for a, b, ok in zip(
                        v["loo"]["per_track_saving_bits"],
                        v["control_artist"]["per_track_saving_bits"],
                        subset) if ok]
                wins = sum(1 for d in diffs if d > 0)
                print(f"- {label}: " + ", ".join(parts) +
                      f"; paired loo-control_artist "
                      f"{100*sum(diffs)/sub_standalone:+.4f}pp, "
                      f"{wins}/{len(diffs)} tracks")


def main():
    with open(sys.argv[1]) as fh:
        data = json.load(fh)
    pop = data["population"]
    print(f"Population: {pop['tracks']} tracks, {pop['performers']} "
          f"performers, {pop['albums_ge3_single_performer']} albums>=3, "
          f"standalone {pop['standalone_bits']/8e6:.2f} MB, "
          f"{pop['residuals']} residuals\n")
    curve(data)
    slices(data)
    loo(data)


if __name__ == "__main__":
    main()
