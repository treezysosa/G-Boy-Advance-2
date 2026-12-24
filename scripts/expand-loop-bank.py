#!/usr/bin/env python3
"""Append observed notes from authorized Sound WAVs. No missing-note synthesis.

Development-only: private manifest has jobs [{spec:{style,mode}}] and files
[{style,name,path}]. Specs may set tempo, takes, firstTake and secondsPerTake;
defaults preserve the original six-take, 120 BPM input contract.
Existing IDs and note data are immutable. WAVs and matching DATs stay private.
"""
import argparse,hashlib,importlib.util,json,re
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def module(name,file):
    spec=importlib.util.spec_from_file_location(name,ROOT/'scripts'/file);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def fingerprint(notes):
    # Ignore velocity and transposition: gain changes cannot disguise a duplicate.
    first=notes[0];return tuple((n[0]-first[0],n[1],n[2]-first[2]) for n in notes)
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('manifest',type=Path);args=parser.parse_args()
    manifest=json.loads(args.manifest.read_text());bank=ROOT/'Source/loops/loop-bank.json';evidence=ROOT/'docs/LOOP_SOURCES.json'
    data=json.loads(bank.read_text());proof=json.loads(evidence.read_text());clips=data['clips'];seen={fingerprint(c['notes']) for c in clips};ids={c['id'] for c in clips}
    old=module('transcribe','transcribe-loop-sources.py');rejected=proof.get('rejectedTranscriptions',[])
    for source in manifest['jobs']:
        spec=source['spec'];style=spec['style'];tempo=float(spec.get('tempo',120));takes=int(spec.get('takes',6));first=ord(spec.get('firstTake','C'));section=float(spec.get('secondsPerTake',16))
        assert 40<=tempo<=240 and 1<=takes<=26 and abs(section*tempo/60-32)<1e-6
        if style not in proof['styles']:proof['styles'].append(style)
        files=[f for f in manifest['files'] if f['style']==style]
        wav=Path(next(f['path'] for f in files if f['name'].endswith('.wav')));dat=Path(next(f['path'] for f in files if f['name'].endswith('.dat')))
        assert wav.is_file() and dat.is_file() and wav.stat().st_size>100000 and dat.stat().st_size>1000
        _,pitch,energy,quality,step=old.analyse(wav);digest=hashlib.sha256(wav.read_bytes()).hexdigest()
        for take in range(takes):
            letter=chr(first+take);ident=re.sub(r'[^a-z0-9]+','-',style.lower()).strip('-')+'-'+letter.lower()
            if ident in ids:continue
            start=take*section
            try:notes=old.transcribe(pitch,energy,quality,step,start,start+section,tempo)
            except AssertionError as ex:rejected.append([ident,str(ex)]);continue
            # Fix endpoint rounding only on newly transcribed material.
            for a,b in zip(notes,notes[1:]):
                if a[2]==b[2] and a[0]+a[1]>b[0]:a[1]=b[0]-a[0]
            notes=[n for n in notes if n[1]>0];minor='minor' in spec['mode'];scale={0,2,3,5,7,8,10} if minor else {0,2,4,5,7,9,11}
            def coverage(root):return sum(n[1] for n in notes if (n[2]-root)%12 in scale)/sum(n[1] for n in notes)
            root=0 if coverage(0)>=.85 else max(range(12),key=coverage)
            if coverage(root)<.85 or len(notes)<4:rejected.append([ident,'Source pitch/key confidence too low']);continue
            fp=fingerprint(notes)
            if fp in seen:rejected.append([ident,'Duplicate pitch/timing transcription']);continue
            seen.add(fp);ids.add(ident);clips.append(dict(id=ident,name=style+' - Take '+letter,style=proof['styles'].index(style),root=root,minor=minor,notes=notes))
            proof['clips'].append(dict(id=ident,sourceSha256=digest,sourceStartSeconds=start,sourceDurationSeconds=section,sourceTempo=tempo,notes=len(notes),diatonicDurationRatio=round(coverage(root),4),transcriptionSha256=hashlib.sha256(json.dumps(notes).encode()).hexdigest()))
        print(style,'accepted',sum(c['style']==proof['styles'].index(style) for c in clips),'takes',flush=True)
    # Keep original A/B indices stable as well as their IDs and note data.
    bank.write_text(json.dumps(data,indent=2)+'\n');proof['version']=3;proof['sourceTempos']=sorted({e['sourceTempo'] for e in proof['clips']});proof.pop('sourceTempo',None);proof['selectableTakes']=sum(c.get('randomEligible',True) for c in clips);proof['rejectedTranscriptions']=rejected;evidence.write_text(json.dumps(proof,indent=2)+'\n')
    module('compilebank','compile-loop-bank.py').compile_bank();print('Rejected source sections:',len(rejected))
if __name__=='__main__':main()
