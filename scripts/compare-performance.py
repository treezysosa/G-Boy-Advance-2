#!/usr/bin/env python3
"""Matched performance report; no universal speed promise or lower-quality DSP."""
import argparse,array,csv,json,statistics,sys
from pathlib import Path
def main():
    parser=argparse.ArgumentParser();parser.add_argument('folder',type=Path);args=parser.parse_args();folder=args.folder
    old=(folder/'reference.f32').read_bytes();new=(folder/'candidate.f32').read_bytes()
    assert len(old)==len(new)==14327808*4,'Numerical comparison scene count changed'
    # Both binaries are built by the same compiler for the same architecture.
    assert old==new,'Optimized DSP changed the reference sample stream'
    report={'referenceCommit':'3ff7a781651586abe0f2e671e039ba6bde8f744d','audioSamples':14327808,'bitIdentical':True,'engines':{},'limits':'Synthetic pad/string and SF2 fixtures; measurements depend on runner hardware and load. No FL Studio or audible review claim.'}
    allrows={}
    for name in ['reference-1','candidate-1','reference-2','candidate-2']:
        rows=list(csv.DictReader((folder/(name+'.csv')).open()));assert len(rows)==672
        assert all(int(r['invalid_samples'])==0 for r in rows);allrows[name]=rows
    for engine in ['synth','sf2']:
        values={}
        for label in ['reference','candidate']:
            values[label]=statistics.mean(sum(float(r['p50_us']) for r in allrows[label+'-'+str(i)] if r['engine']==engine) for i in [1,2])
        report['engines'][engine]={'referenceSumP50Us':values['reference'],'candidateSumP50Us':values['candidate'],'callbackCostReductionPercent':100*(1-values['candidate']/values['reference'])}
    (folder/'performance.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
if __name__=='__main__':main()
