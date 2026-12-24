#!/usr/bin/env python3
"""Check provenance, immutable old takes, and pitch/rhythm variety, ignoring gain."""
import argparse,difflib,hashlib,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    parser=argparse.ArgumentParser();parser.add_argument('--reference',type=Path);args=parser.parse_args()
    bank=json.loads((ROOT/'Source/loops/loop-bank.json').read_text());proof=json.loads((ROOT/'docs/LOOP_SOURCES.json').read_text());clips=bank['clips'];evidence={c['id']:c for c in proof['clips']}
    assert len(clips)==134 and len(evidence)==134 and len({c['id'] for c in clips})==134
    for c in clips:assert hashlib.sha256(json.dumps(c['notes']).encode()).hexdigest()==evidence[c['id']]['transcriptionSha256'],c['id']
    if args.reference:
        old_levels=json.loads((args.reference/'Presets/factory-levels.json').read_text());new_levels=json.loads((ROOT/'Presets/factory-levels.json').read_text())
        old_levels.pop('recipeSha256');new_levels.pop('recipeSha256');assert old_levels==new_levels,'Factory calibration values changed'
        import re
        source=(args.reference/'Source/loops/LoopBank.h').read_text()
        for ident,ni in re.findall(r'\{"([^"]+)","[^"]+",\d+,\d+,(?:true|false),notes(\d+),events\d+\}',source):
            raw=re.search(r'notes'+ni+r' \{\{(.*?)\}\};',source).group(1)
            notes=[list(map(int,n.split(','))) for n in re.findall(r'\{([^{}]+)\}',raw)]
            assert next(c['notes'] for c in clips if c['id']==ident)==notes,'Old source changed: '+ident
    active=[c for c in clips if c.get('randomEligible',True)];assert len(active)==129
    highest=[0,None,None]
    for window in [16*960,32*960]:
        tokens=[]
        for c in active:
            notes=[n for n in c['notes'] if n[0]<window];assert notes
            tokens.append([(n[2]-notes[0][2],round((n[0]-notes[0][0])/120),round(min(n[1],window-n[0])/120)) for n in notes])
        for i,a in enumerate(active):
            for j,b in enumerate(active[:i]):
                score=difflib.SequenceMatcher(None,tokens[i],tokens[j],autojunk=False).ratio()
                if score>highest[0]:highest=[score,a['id'],b['id']]
                assert score<=.9,(window,a['id'],b['id'],score)
    print(json.dumps({'selectable':len(active),'compatibilityOnly':len(clips)-len(active),'highestQuantizedPitchRhythmOverlap':highest,'humanListening':'not performed'},indent=2))
if __name__=='__main__':main()
