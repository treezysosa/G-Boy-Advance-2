#!/usr/bin/env python3
"""Verify exact owner-supplied MIDI references, including explicit trailing silence."""
from pathlib import Path
import base64,collections,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1]
def read(data):
    assert data[:4]==b'MThd'
    fmt,tracks,ppq=struct.unpack('>HHH',data[8:14]);assert fmt in (0,1) and 0<ppq<32768
    position=8+int.from_bytes(data[4:8],'big');notes=[];tempo=None;end=0
    for _ in range(tracks):
        assert data[position:position+4]==b'MTrk';stop=position+8+int.from_bytes(data[position+4:position+8],'big');offset=position+8;tick=0;running=0;active=collections.defaultdict(collections.deque)
        def vlq():
            nonlocal offset
            value=0
            for _ in range(4):
                byte=data[offset];offset+=1;value=(value<<7)|(byte&127)
                if byte<128:return value
            raise AssertionError('Oversized variable-length MIDI field')
        while offset<stop:
            tick+=vlq();status=data[offset]
            if status>=128:offset+=1
            else:status=running
            if status==255:
                kind=data[offset];offset+=1;size=vlq();payload=data[offset:offset+size];offset+=size
                if kind==81 and tempo is None:tempo=60000000/int.from_bytes(payload,'big')
            elif status in (240,247):
                size=vlq();offset+=size
            else:
                assert 128<=status<240;running=status;kind=status&240;channel=status&15;size=1 if kind in (192,208) else 2;payload=data[offset:offset+size];offset+=size
                if kind==144 and payload[1]:active[channel,payload[0]].append((tick,payload[1]))
                elif kind==128 or (kind==144 and payload[1]==0):
                    assert active[channel,payload[0]],'Unmatched note-off'
                    begin,velocity=active[channel,payload[0]].popleft();notes.append([round(begin*960/ppq),round((tick-begin)*960/ppq),payload[0],velocity])
        assert not any(active.values()),'Unterminated note'
        end=max(end,round(tick*960/ppq));position=stop
    return sorted(notes),tempo,end

def main():
    sources=[]
    for manifest in ['USER_MIDI_SOURCES.json','FLORIDA_MIDI_SOURCES.json','DETROIT_MIDI_SOURCES.json','FLINT_MIDI_SOURCES.json','WEST_COAST_MIDI_SOURCES.json','DARK_EXPANSION_MIDI_SOURCES.json']:
        rows=json.loads((ROOT/'docs'/manifest).read_text())['clips'];assert len(rows)==5;sources.extend(rows)
    bank=json.loads((ROOT/'Source/loops/loop-bank.json').read_text())['clips']
    total=0
    for source in sources:
        data=base64.b64decode(source['sourceMidiBase64'],validate=True);assert hashlib.sha256(data).hexdigest()==source['sourceSha256']
        notes,tempo,end=read(data);clip=next(c for c in bank if c['id']==source['id'])
        assert notes==source['notes'] and source.get('playbackNotes',notes)==clip['notes'] and end==source.get('midiEndTick',source['lengthTicks']) and source['lengthTicks']==clip['lengthTicks']
        if 'playbackNotes' in source:
            assert source.get('endTrimTicks')==120 and source['midiEndTick']==15480 and source['lengthTicks']==15360
            assert source['playbackNotes']==[[t,min(d,source['lengthTicks']-t),k,v] for t,d,k,v in notes]
            assert sum(a!=b for a,b in zip(notes,source['playbackNotes']))==1
        assert abs(tempo-source['bpm'])<.001 and clip['sourceTempo']==source['bpm']
        assert clip['root']==source['root'] and clip['minor'] is True and clip['style']==(5 if source['id'].startswith('user-west-coast-') else 19 if source['id'].startswith('user-flint-') else 1 if source['id'].startswith('user-detroit-') else 6 if source['id'].startswith('user-florida-') else 20)
        total+=len(notes)
    print(f'PASS {len(sources)} supplied SMF hashes; {total} original notes; documented playback alignment; timing, velocity, explicit trailing silence, inferred key and source BPM metadata.')
if __name__=='__main__':main()
