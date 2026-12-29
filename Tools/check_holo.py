"""Inspect real Wira.Play.MainRoute campaign or isolated chamber logs. Python 3."""
import argparse
from collections import Counter
from pathlib import Path
import re


def check(path):
    raw = path.read_text(encoding='utf-8-sig', errors='replace')
    log = '\n'.join(line for line in raw.splitlines() if ' [log]' not in line)

    def require(ok, message):
        if not ok:
            raise SystemExit(f'{path.name} failed - {message}')

    lab = 'HOLO_LAB_PASS three isolated rooms' in log
    kinds = range(6, 9) if lab else range(9)
    require('Result={Success} Name={MainRoute}' in log, 'no successful automation result')
    require(not re.search(r'WALK_FAIL|Result=\{Fail\}|Fatal error|Ensure condition failed|: Error:', log),
            'failure, error or ensure in log')
    # Some packaged UE builds omit tracing markers. Match their actual dated files.
    stamps = re.findall(r'^\[([\d.:-]+)\]', log, re.M)
    captures = set()
    folder = path.parent.parent / 'WalkQA' / path.stem / 'Saved/Screenshots/Windows'
    if stamps and folder.is_dir():
        from datetime import datetime, timezone
        def stamp(s):
            return datetime.strptime(s, '%Y.%m.%d-%H.%M.%S:%f').replace(tzinfo=timezone.utc).timestamp()
        begin, end = stamp(stamps[0]), stamp(stamps[-1])
        captures = {p.stem[:-5] for p in folder.glob('*.png') if p.stem[-5:].isdigit()
                    and begin-1 <= p.stat().st_mtime <= end+2 and p.stat().st_size > 1024}

    def captured(name):
        return name in captures or bool(re.search(r'Tracing Screenshot "' + name + r'\d{5}"', log))

    solved = Counter(map(int, re.findall(r'WALK_SOLVED kind=(\d) clues=\d+ H=3', log)))
    returned = Counter(map(int, re.findall(r'BAY_RETURN kind=(\d)', log)))
    require(solved == returned and set(solved) == set(kinds), 'mismatched hint, solve or return')
    if lab:
        require('HOLO_RANGE distant click rejected' in log, 'missing distance check')
        gap = re.search(r'HOLO_RAPID gap=([\d.]+)', log)
        require(gap and 0 < float(gap[1]) < .20, 'rapid presses not measured')
        require(re.findall(r'HOLO_PASSED k=(\d) unlocked=1', log) == list('678'), 'locked lab reward')
    else:
        require('WALK_SUCCESS START' in log, 'not a full campaign')
        require('WALK_SOLVED kind=0 clues=7 H=3' in log, 'code without all three files')
        require('BAY_CODE wrong entry rejected, signs preserved' in log, 'missing wrong-code probe')
        for j in range(3):
            require(f'HOLO_CLUE i={j} mask={(2 << j)-1} review=ok' in log, 'missing clue or review')
    keys = re.findall(r'HOLO_PRESS k=(\d) i=\d input=(LMB|E) both=(\d)', log)
    for k in kinds:
        presses = [(method, both) for kind, method, both in keys if int(kind) == k]
        require(presses.count(('LMB', '1')) == solved[k], f'no dual-input probe for {k}')
        if k != 4:
            require(('E', '0') in presses, f'no alternate press for {k}')
        for tag in ('BayPanel', 'BaySuccess', 'HoloFocus', 'HoloPulse', 'HoloPlay'):
            require(captured(f'{tag}{k}'), f'no capture {tag}{k}')
        for tier in range(4):
            require(captured(f'BayHint{k}_{tier}'), f'missing hint {k}.{tier}')
    print(path.name, 'PASS', dict(solved), 'primary inputs', dict(Counter(x[1] for x in keys)),
          'simultaneous probes', sum(x[2] == '1' for x in keys))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('logs', type=Path, nargs='+')
    for item in parser.parse_args().logs:
        check(item)
