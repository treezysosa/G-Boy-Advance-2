#!/usr/bin/env python3
"""Verify the 0.27.2 removal against a prior 654-preset factory tree.

Reads source/parameter metadata only. It never modifies user libraries or audio.
"""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def load(root, name):
    return json.loads((root / name).read_text(encoding='utf-8'))

def rows(root):
    return [line for line in (root / 'Source/FactoryData.h').read_text().splitlines()
            if line.lstrip().startswith('{"factory.') and '{{' in line]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', required=True, type=Path)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/woodwinds-removal-proof.json')
    args = parser.parse_args()
    before = load(args.reference, 'Presets/factory.json')['presets']
    after = load(ROOT, 'Presets/factory.json')['presets']
    removed = [patch for patch in before if patch['category'] == 'Woodwinds']
    ids = {patch['id'] for patch in removed}
    assert len(before) == 654 and len(removed) == 20
    assert after == [patch for patch in before if patch['id'] not in ids]
    assert len(after) == 634 and len({patch['category'] for patch in after}) == 19
    assert not {'Woodwinds', 'Percussion'} & {patch['category'] for patch in after}
    assert rows(ROOT) == [line for line in rows(args.reference) if '"Woodwinds"' not in line]
    registry_before = load(args.reference, 'Presets/factory-index.json')['presets']
    registry_after = load(ROOT, 'Presets/factory-index.json')['presets']
    assert len(registry_before) == len(registry_after) == 754
    for old, new in zip(registry_before, registry_after):
        expected = dict(old)
        if old['id'] in ids:
            assert not old.get('retired')
            expected['retired'] = True
        assert new == expected
    assert sum(bool(p.get('retired')) for p in registry_after) == 120
    designs_before = load(args.reference, 'Presets/expansion-designs.json')['designs']
    designs_after = load(ROOT, 'Presets/expansion-designs.json')['designs']
    assert designs_after == {name: p for name, p in designs_before.items() if p['category'] != 'Woodwinds'}
    assert len(designs_after) == 36
    levels_before = load(args.reference, 'Presets/factory-levels.json')
    levels_after = load(ROOT, 'Presets/factory-levels.json')
    for key in ['volumes', 'presetTargets']:
        assert levels_after[key] == {i: v for i, v in levels_before[key].items() if i not in ids}
    assert levels_after['gainCeilingIds'] == [i for i in levels_before['gainCeilingIds'] if i not in ids]
    assert levels_after['targets'] == {c: v for c, v in levels_before['targets'].items() if c != 'Woodwinds'}
    expected_levels = dict(levels_before)
    expected_levels.pop('recipeSha256')
    for key in ['volumes', 'presetTargets']:
        expected_levels[key] = {i: v for i, v in expected_levels[key].items() if i not in ids}
    expected_levels['gainCeilingIds'] = [i for i in expected_levels['gainCeilingIds'] if i not in ids]
    expected_levels['targets'] = {c: v for c, v in expected_levels['targets'].items() if c != 'Woodwinds'}
    actual_levels = dict(levels_after)
    actual_levels.pop('recipeSha256')
    assert actual_levels == expected_levels, 'Calibration metadata or retained values changed'
    for path in (ROOT / 'Presets').glob('*.json'):
        if path.name not in {'factory.json', 'factory-index.json', 'factory-levels.json', 'expansion-designs.json'}:
            assert path.read_bytes().replace(b'\r\n', b'\n') == (args.reference / 'Presets' / path.name).read_bytes().replace(b'\r\n', b'\n'), path.name
    for name in ['Source/dsp/ParameterList.inc', 'Source/UiSkins.h']:
        assert (ROOT / name).read_bytes().replace(b'\r\n', b'\n') == (args.reference / name).read_bytes().replace(b'\r\n', b'\n'), name
    proof = dict(removedCategory='Woodwinds', removedPresets=20, remainingPresets=634,
                 categories=19, hostSlots=754, retiredSlots=120,
                 retainedDictionariesIdentical=True, retainedGeneratedRowsIdentical=True,
                 retainedLevelsIdentical=True, registryIdentitiesUnchanged=True,
                 removedIds=sorted(ids))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(proof, indent=2) + '\n', encoding='utf-8')
    print('PASS Woodwinds removal: 634 exact retained sounds, 19 categories, 754 stable host slots, 120 reserved.')

if __name__ == '__main__':
    main()
