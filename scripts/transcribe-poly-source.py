#!/usr/bin/env python3
"""Analyse existing authorized piano audio; never compose or fill missing notes.

Development-only dependencies: basic-pitch==0.4.0 (Apache-2.0), its ONNX model
and analysis dependencies. Neither model nor Python is a plugin dependency.
Input is an already-created recording, not a URL or generation prompt.
"""
import argparse,hashlib,json
from pathlib import Path
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('wav',type=Path);parser.add_argument('model',type=Path);parser.add_argument('output',type=Path);args=parser.parse_args()
    import onnxruntime
    onnxruntime.disable_telemetry_events()
    from basic_pitch.inference import predict
    _,_,events=predict(args.wav,args.model,onset_threshold=.55,frame_threshold=.35,minimum_note_length=100,minimum_frequency=65.4,maximum_frequency=2093,multiple_pitch_bends=False,melodia_trick=False,midi_tempo=120)
    notes=[dict(start=float(a),end=float(b),key=int(k),amplitude=float(v)) for a,b,k,v,*_ in events]
    args.output.write_text(json.dumps({'sourceSha256':hashlib.sha256(args.wav.read_bytes()).hexdigest(),'model':'Spotify Basic Pitch 0.4.0 ICASSP 2022 ONNX','modelSha256':hashlib.sha256(args.model.read_bytes()).hexdigest(),'events':notes},indent=2)+'\n')
    print('Observed',len(notes),'existing note events')
if __name__=='__main__':main()
