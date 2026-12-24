#!/usr/bin/env python3
"""Transcribe existing, authorized Sound recordings; never invent or fill notes.

Development-only tool (NumPy/SciPy). Input is a private JSON manifest listing
Sound WAV paths, style labels and the requested source key. The runtime ships
only the resulting transcriptions and plays/retimes those existing phrases.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import numpy as np
from scipy.io import wavfile
from scipy.signal import find_peaks, resample_poly, medfilt

ROOT=Path(__file__).resolve().parents[1]
STYLES=['Hip Hop','Detroit Hip Hop','Milwaukee Hip Hop','Atlanta Trap','Trap','West Coast Hip Hop','Florida Hip Hop','Pop','Funk','Disco','Country','Rock','Indie Rock','City Pop','Soul','70s Soul','Boom Bap']

def analyse(path):
    rate,raw=wavfile.read(path)
    audio=raw.astype(np.float64)/(32768 if raw.dtype==np.int16 else 2147483648 if raw.dtype==np.int32 else 1)
    if audio.ndim>1:audio=audio.mean(axis=1)
    assert rate%12000==0,'Source needs a lossless integer downsample to 12 kHz'
    audio=resample_poly(audio,1,rate//12000)
    size,hop=1024,120
    frames=1+(len(audio)-size)//hop
    pitch=np.full(frames,-1.0);energy=np.zeros(frames);quality=np.zeros(frames)
    lag=np.arange(256)
    for frame in range(frames):
        x=audio[frame*hop:frame*hop+size];x=x-x.mean();energy[frame]=np.sqrt(np.mean(x*x))
        if energy[frame]<.0002:continue
        correlation=np.fft.irfft(np.abs(np.fft.rfft(x,2048))**2,2048)[:256]
        power=np.r_[0,np.cumsum(x*x)]
        nsdf=2*correlation/np.maximum(1e-15,power[size-lag]+power[size]-power[lag])
        peaks=find_peaks(nsdf[8:200])[0]+8
        if not len(peaks):continue
        candidates=peaks[nsdf[peaks]>=max(.78,float(max(nsdf[peaks]))*.94)]
        if not len(candidates):continue
        k=int(candidates[0]);a,b,c=nsdf[k-1:k+2]
        offset=.5*(a-c)/(a-2*b+c) if a-2*b+c else 0
        value=69+12*np.log2(12000/(k+offset)/440)
        if 36<=value<=96 and abs(value-round(value))<.4:pitch[frame]=round(value);quality[frame]=nsdf[k]
    filtered=medfilt(pitch,5)
    return audio,filtered,energy,quality,hop/12000

def transcribe(pitch,energy,quality,step,start,end,tempo=120):
    first,last=int(start/step),min(len(pitch),int(end/step))
    threshold=max(.0006,float(np.max(energy[first:last]))*.065)
    active=np.where((energy>threshold)&(quality>.78),pitch,-1)
    # Stable observed pitches only. Tiny uncertain runs are dropped, not filled.
    groups=[];begin=first
    for i in range(first+1,last+1):
        changed=i==last or active[i]!=active[begin]
        repeated=False
        if i<last and active[i]>=0 and i-begin>=10:
            repeated=energy[i]>max(threshold*2,energy[max(first,i-3)]*1.8) and energy[i]>energy[i-1]*1.06
        if changed or repeated:
            key=int(active[begin]);duration=(i-begin)*step
            if key>=0 and duration>=.06:
                # Frame centre and detector latency are shared by start/end.
                at=max(0,begin*step-start);stop=min(end-start,i*step-start)
                groups.append((at,stop,key,float(np.max(energy[begin:i]))))
            begin=i
    assert len(groups)>=4,'Too little confidently pitched source material'
    peak=max(n[3] for n in groups)
    notes=[]
    for at,stop,key,level in groups:
        tick=round(at*(tempo/60)*960);duration=max(1,round((stop-at)*(tempo/60)*960))
        duration=min(duration,32*960-tick)
        if duration>0:notes.append([tick,duration,key,int(np.clip(round(58+48*np.sqrt(level/peak)),40,115))])
    return notes

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('manifest',type=Path);args=parser.parse_args()
    manifest=json.loads(args.manifest.read_text());clips=[];evidence=[]
    for source in manifest:
        wav=next(Path(f.get('saved_path',f['path'])) for f in source['files'] if f['name'].endswith('.wav'))
        audio,pitch,energy,quality,step=analyse(wav);digest=hashlib.sha256(wav.read_bytes()).hexdigest()
        for family,style in enumerate(source['spec']['styles']):
            minor='minor' in source['spec']['mode']
            for take in range(2):
                start=(family*2+take)*16;notes=transcribe(pitch,energy,quality,step,start,start+16)
                identifier=re.sub(r'[^a-z0-9]+','-',style.lower()).strip('-')+'-'+('a' if take==0 else 'b')
                clip={'id':identifier,'name':style+' - Take '+('A' if take==0 else 'B'),'style':STYLES.index(style),'root':0,'minor':minor,'notes':notes}
                scale={0,2,3,5,7,8,10} if minor else {0,2,4,5,7,9,11}
                coverage=sum(n[1] for n in notes if n[2]%12 in scale)/sum(n[1] for n in notes)
                assert coverage>=.85,(identifier,'Source key could not be verified',coverage)
                fingerprint=hashlib.sha256(json.dumps(notes).encode()).hexdigest()
                clips.append(clip);evidence.append({'id':identifier,'sourceSha256':digest,'sourceStartSeconds':start,'sourceDurationSeconds':16,'sourceTempo':120,'notes':len(notes),'diatonicDurationRatio':round(coverage,4),'transcriptionSha256':fingerprint})
    assert len(clips)==34 and len({c['id'] for c in clips})==34
    assert len({e['transcriptionSha256'] for e in evidence})==34,'Duplicate takes'
    clips.sort(key=lambda c:(c['style'],c['id']))
    lines=['#pragma once','#include "LoopTypes.h"','#include <array>','',
           '// Existing Sound-generated source performances, transcribed from their WAVs.',
           '// No handwritten or algorithmically composed melodies. See docs/LOOP_SOURCES.json.',
           'namespace gba::loops {', 'inline constexpr std::array<std::string_view,17> styles {{'+','.join(json.dumps(s) for s in STYLES)+'}};']
    for i,c in enumerate(clips):
        notes=c['notes'];events=sorted([(n[0],n[2],n[3],True) for n in notes]+[(n[0]+n[1],n[2],0,False) for n in notes],key=lambda e:(e[0],e[3],e[1]))
        lines.append(f'inline constexpr std::array<Note,{len(notes)}> notes{i} {{{{'+','.join('{'+','.join(map(str,n))+'}' for n in notes)+'}};')
        lines.append(f'inline constexpr std::array<SourceEvent,{len(events)}> events{i} {{{{'+','.join('{'+f'{t},{key},{velocity},'+str(on).lower()+'}' for t,key,velocity,on in events)+'}};')
    lines.append('inline constexpr std::array<Clip,34> clips {{')
    for i,c in enumerate(clips):lines.append('{'+','.join([json.dumps(c['id']),json.dumps(c['name'],ensure_ascii=False),str(c['style']),str(c['root']),str(c['minor']).lower(),f'notes{i}',f'events{i}'])+'},')
    lines+=['}};','}']
    (ROOT/'Source/loops/LoopBank.h').write_text('\n'.join(lines)+'\n')
    (ROOT/'docs/LOOP_SOURCES.json').write_text(json.dumps({'format':'gba2.loop-source-evidence','version':1,'origin':'Original instrumental piano performances generated with the Sound plugin. MIDI contains only transcribed source notes. No commercial recordings or game audio.','sourceTempo':120,'sourceBeats':32,'styles':STYLES,'clips':evidence,'limits':'Numerical pitch/key checks do not replace human listening. Sources were not audibly reviewed in this environment. 16-bar playback repeats an existing 8-bar performance; random selects source takes, rather than composing new notes.'},indent=2)+'\n')
    print('Transcribed',len(clips),'source melodies across',len(STYLES),'styles; all source-key and nonduplicate checks passed')

if __name__=='__main__':main()
