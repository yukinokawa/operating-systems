#!/usr/bin/env python3


import collections
import os
import matplotlib.pyplot as plt

VA_BITS = 12
OFFSET_BITS = 3
VPN_BITS = VA_BITS - OFFSET_BITS
NUM_PAGES = 1 << VPN_BITS


def load_tc_vpn_counts(path):
    counts = [0] * NUM_PAGES
    with open(path, "r") as f:
        first = f.readline()
        try:
            _ = int(first.strip())
        except ValueError:
            f.seek(0)
        for line in f:
            line = line.strip()
            if not line:
                continue
            va = int(line, 16)
            va &= (1 << VA_BITS) - 1
            vpn = va >> OFFSET_BITS
            if 0 <= vpn < NUM_PAGES:
                counts[vpn] += 1
    return counts


def plot_page_frequency(vpn_counts, title, out_png):
    x = list(range(NUM_PAGES))
    y = vpn_counts
    plt.figure(figsize=(10, 4))
    plt.bar(x, y)
    plt.title(f"Page Access Frequency ({title})")
    plt.xlabel("VPN")
    plt.ylabel("Access Count")
    plt.tight_layout()
    plt.savefig(out_png)
    plt.close()


def analyze_log_file(path):
    with open(path, "r") as f:
        text = f.read()
    blocks = text.strip().split("\n\n")
    total = 0
    tlb_miss_access = 0
    pt_miss_access = 0
    for b in blocks:
        b_stripped = b.strip()
        if not b_stripped:
            continue
        total += 1
        if "TLB Miss:" in b_stripped:
            tlb_miss_access += 1
        if "Page Table Miss:" in b_stripped:
            pt_miss_access += 1
    return {
        "total": total,
        "tlb_miss": tlb_miss_access,
        "pt_miss": pt_miss_access,
    }


def plot_rates(dist_names, stats_dict,
               out_tlb_png="tlb_miss_rates.png",
               out_pf_png="page_fault_rates.png"):
    tlb_rates = []
    pf_rates = []

    print("\n=== LRU Simulation Results ===")
    print("dist\taccess\tTLB_miss\tTLB_miss_rate\tPT_miss\tPT_miss_rate")

    for name in dist_names:
        s = stats_dict[name]
        total = s["total"]
        tlb_miss = s["tlb_miss"]
        pt_miss = s["pt_miss"]
        tlb_rate = tlb_miss / total if total > 0 else 0.0
        pf_rate = pt_miss / total if total > 0 else 0.0
        tlb_rates.append(tlb_rate)
        pf_rates.append(pf_rate)
        print(f"{name}\t{total}\t{tlb_miss}\t{tlb_rate:.4f}\t{pt_miss}\t{pf_rate:.4f}")

    x = list(range(len(dist_names)))

    plt.figure(figsize=(6, 4))
    plt.bar(x, tlb_rates)
    plt.xticks(x, dist_names)
    plt.ylabel("TLB Miss Rate")
    plt.title("TLB Miss Rate per Distribution (LRU)")
    plt.tight_layout()
    plt.savefig(out_tlb_png)
    plt.close()

    plt.figure(figsize=(6, 4))
    plt.bar(x, pf_rates)
    plt.xticks(x, dist_names)
    plt.ylabel("Page Fault Rate")
    plt.title("Page Fault Rate per Distribution (LRU)")
    plt.tight_layout()
    plt.savefig(out_pf_png)
    plt.close()


def main():
    tc_files = {
        "uniform":   "tc_uniform.txt",
        "zipf_0.5":  "tc_zipf_05.txt",
        "zipf_1.0":  "tc_zipf_10.txt",
        "zipf_1.5":  "tc_zipf_15.txt",
    }

    log_files = {
        "uniform":   "log_uniform.txt",
        "zipf_0.5":  "log_zipf_05.txt",
        "zipf_1.0":  "log_zipf_10.txt",
        "zipf_1.5":  "log_zipf_15.txt",
    }

    for name, path in tc_files.items():
        if not os.path.exists(path):
            print(f"[!] testcase not found: {path}")
            continue
        counts = load_tc_vpn_counts(path)
        out_png = f"freq_{name}.png"
        plot_page_frequency(counts, title=name, out_png=out_png)

    stats = {}
    for name, path in log_files.items():
        if not os.path.exists(path):
            print(f"[!] log not found: {path}")
            continue
        s = analyze_log_file(path)
        stats[name] = s

    if len(stats) == len(log_files):
        dist_names = ["uniform", "zipf_0.5", "zipf_1.0", "zipf_1.5"]
        plot_rates(dist_names, stats,
                   out_tlb_png="tlb_miss_rates.png",
                   out_pf_png="page_fault_rates.png")
    else:
        print("[!] some log files missing; skip rate graphs.")


if __name__ == "__main__":
    main()