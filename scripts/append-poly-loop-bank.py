#!/usr/bin/env python3
"""Append observed notes from an authorized original Sound performance.

Development-only. The input WAV and matching DAT are kept outside the source
package. Events come from transcribe-poly-source.py; missing notes are never
composed. Existing clips and their ordering remain unchanged.
"""
import argparse, hashlib, importlib.util, json, math, re
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

def append(args):
    assert args.wav.is_file() and args.dat.is_file() and args.dat.stat().st_size > 1000
    observed = json.loads(args.events.read_text())
    digest = hashlib.sha256(args.wav.read_bytes()).hexdigest()
    assert observed['sourceSha256'] == digest
    assert 40 <= args.tempo <= 240 and 1 <= args.takes <= 26
    section = 32 * 60 / args.tempo
    bank_file = ROOT / 'Source/loops/loop-bank.json'
    proof_file = ROOT / 'docs/LOOP_SOURCES.json'
    bank, proof = json.loads(bank_file.read_text()), json.loads(proof_file.read_text())
    assert args.style not in proof['styles'], 'Use a new bank label; existing identities are immutable.'
    style = len(proof['styles']); additions, evidence = [], []
    scale = {0, 2, 3, 5, 7, 8, 10}
    for i in range(args.takes):
        start, end = i * section, (i + 1) * section
        notes = []
        for event in observed['events']:
            at, stop, key, amplitude = event['start'], event['end'], event['key'], event['amplitude']
            assert all(math.isfinite(x) for x in (at, stop, key, amplitude))
            if not (start <= at < end and stop - at >= .06 and 36 <= key <= 96):
                continue
            tick = round((at - start) * args.tempo / 60 * 960)
            duration = min(round((stop - at) * args.tempo / 60 * 960), 30720 - tick)
            if duration > 0:
                notes.append([tick, duration, int(key), min(115, max(40, round(58 + 48 * max(0, amplitude) ** .5)))])
        notes.sort(key=lambda n: (n[0], n[2], n[1]))
        # Trim only overlapping same-key tails; retain observed attacks/pitches.
        previous = {}
        for note in notes:
            if note[2] in previous:
                old = previous[note[2]]
                old[1] = min(old[1], note[0] - old[0])
            previous[note[2]] = note
        notes = [n for n in notes if n[1] > 0]
        assert len(notes) >= 4, 'Insufficient confidently observed notes.'
        def coverage(root):
            return sum(n[1] for n in notes if (n[2] - root) % 12 in scale) / sum(n[1] for n in notes)
        root = 0 if coverage(0) >= .85 else max(range(12), key=coverage)
        assert coverage(root) >= .85, 'Source key confidence too low; do not fill notes.'
        ident = re.sub(r'[^a-z0-9]+', '-', args.style.lower()).strip('-') + '-' + chr(97 + i)
        active, maximum = 0, 0
        for _, delta in sorted([(n[0], 1) for n in notes] + [(n[0] + n[1], -1) for n in notes]):
            active += delta; maximum = max(maximum, active)
        additions.append(dict(id=ident, name=args.style + ' - Take ' + chr(65 + i), style=style, root=root, minor=True, notes=notes))
        evidence.append(dict(id=ident, sourceSha256=digest, sourceStartSeconds=start,
            sourceDurationSeconds=section, sourceTempo=args.tempo, notes=len(notes),
            maximumObservedPolyphony=maximum, diatonicDurationRatio=round(coverage(root), 4),
            transcriptionSha256=hashlib.sha256(json.dumps(notes).encode()).hexdigest(),
            transcriber=observed['model'], transcriberModelSha256=observed['modelSha256'],
            transcriberLicence='Apache-2.0; development-only, not distributed with plugin'))
    assert len({c['id'] for c in bank['clips'] + additions}) == len(bank['clips']) + len(additions)
    bank['clips'].extend(additions); proof['styles'].append(args.style); proof['clips'].extend(evidence)
    proof['sourceTempos'] = sorted({c['sourceTempo'] for c in proof['clips']})
    proof['selectableTakes'] = sum(c.get('randomEligible', True) for c in bank['clips'])
    bank_file.write_text(json.dumps(bank, indent=2) + '\n'); proof_file.write_text(json.dumps(proof, indent=2) + '\n')
    spec = importlib.util.spec_from_file_location('compilebank', ROOT / 'scripts/compile-loop-bank.py')
    compiler = importlib.util.module_from_spec(spec); spec.loader.exec_module(compiler); compiler.compile_bank()
    print('Appended', len(additions), 'observed phrases:', [(c['id'], len(c['notes'])) for c in additions])

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('wav', 'dat', 'events'): p.add_argument('--' + name, type=Path, required=True)
    p.add_argument('--style', required=True); p.add_argument('--tempo', type=float, required=True)
    p.add_argument('--takes', type=int, required=True)
    append(p.parse_args())
