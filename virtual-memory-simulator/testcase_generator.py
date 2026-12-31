#!/usr/bin/env python3

# PA3 Testcase Generator (uniform / zipfian)

import argparse
import random
import bisect

VA_BITS = 12
PAGE_SIZE = 8
OFFSET_BITS = 3
VPN_BITS = VA_BITS - OFFSET_BITS
NUM_PAGES = 1 << VPN_BITS        # 512 pages
NUM_ACCESSES = 10000


def sample_uniform_page():
    return random.randrange(NUM_PAGES)


def build_zipf_cdf(N, s):
    weights = [1.0 / ((k + 1) ** s) for k in range(N)]
    total = sum(weights)
    cdf = []
    acc = 0.0
    for w in weights:
        acc += w / total
        cdf.append(acc)
    cdf[-1] = 1.0
    return cdf


def sample_zipf_page(cdf):
    r = random.random()
    idx = bisect.bisect_left(cdf, r)
    return min(idx, len(cdf) - 1)


def page_to_va(vpn):
    offset = random.randrange(PAGE_SIZE)
    return (vpn << OFFSET_BITS) | offset


def generate_uniform():
    for _ in range(NUM_ACCESSES):
        yield page_to_va(sample_uniform_page())


def generate_zipf(s):
    cdf = build_zipf_cdf(NUM_PAGES, s)
    for _ in range(NUM_ACCESSES):
        yield page_to_va(sample_zipf_page(cdf))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("-d", "--dist", choices=["uniform", "zipfian"], required=True)
    parser.add_argument("-s", "--s", type=float, default=1.0)
    parser.add_argument("--seed", type=int, default=None)
    args = parser.parse_args()

    if args.seed is not None:
        random.seed(args.seed)

    print(NUM_ACCESSES)

    if args.dist == "uniform":
        for va in generate_uniform():
            print(f"0x{va:03x}")
    else:
        for va in generate_zipf(args.s):
            print(f"0x{va:03x}")


if __name__ == "__main__":
    main()
