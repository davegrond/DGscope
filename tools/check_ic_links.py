"""Audit catalogue references without downloading entire PDFs. Python 3, stdlib."""
import argparse
import concurrent.futures
from collections import Counter
import json
import random
import ssl
import threading
import time
from pathlib import Path
from urllib.error import HTTPError
from urllib.parse import urlsplit
from urllib.request import Request, urlopen


def inspect_url(url, context):
    request = Request(url, headers={"Range": "bytes=0-2047", "User-Agent": "DGscope/IC-reference-check"})
    try:
        with urlopen(request, timeout=9, context=context) as response:
            data = response.read(2048)
            status = "pdf" if b"%PDF-" in data[:1024] else "review"
            return [status, response.status, response.geturl()]
    except HTTPError as exc:
        return ["missing" if exc.code in (404, 410) else "unknown", exc.code, exc.geturl()]
    except (OSError, ValueError) as exc:
        return ["unknown", str(exc), url]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, help="JSON list of additional URLs to check instead")
    parser.add_argument("--output", type=Path, default=Path("build/ic-audit.jsonl"))
    args = parser.parse_args()
    if args.input:
        urls = set(json.loads(args.input.read_text(encoding="utf-8")))
    else:
        rows = json.loads(Path("data/ic/chips.json").read_text(encoding="utf-8"))
        urls = {row[3] for row in rows if row[3]}
    args.output.parent.mkdir(exist_ok=True, parents=True)
    context = ssl.create_default_context()
    limits = {urlsplit(u).hostname: threading.Semaphore(3) for u in urls}

    def check(url):
        with limits[urlsplit(url).hostname]:
            result = inspect_url(url, context)
            time.sleep(0.12)
            return [url, *result]

    queue = sorted(urls)
    random.Random(42).shuffle(queue)
    totals = Counter()
    with args.output.open("w", encoding="utf-8") as log, concurrent.futures.ThreadPoolExecutor(16) as pool:
        for future in concurrent.futures.as_completed(pool.submit(check, url) for url in queue):
            record = future.result()
            totals[record[1]] += 1
            print(json.dumps(record), file=log, flush=True)
    print(f"{len(queue)} unique URLs: {dict(sorted(totals.items()))}")


if __name__ == "__main__":
    main()
