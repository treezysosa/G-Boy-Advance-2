#!/usr/bin/env python3
"""Bind a corrected native UI harness to the unchanged, already-built runtime."""
from pathlib import Path
import hashlib,json,os,re,sys

root=Path(__file__).resolve().parents[1]
vst=root/'build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/Contents/x86_64-win/G Boy Advance 2.vst3'
exe=root/'build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe'
assert hashlib.sha256(vst.read_bytes()).hexdigest()=='d6b965987ca210299d856b8a81ac23a8f147ee55c8dda5cfdc7ff659799fd592'
assert hashlib.sha256(exe.read_bytes()).hexdigest()=='5afcf587f96ef48b7489b859d95b6e1f5f25c136cda53420711424e79a544c1d'
log=(root/'build/Testing/Temporary/LastTest.log').read_text(errors='replace')
assert log.count('Test Passed.')==16 and log.count('Test Failed.')==2
assert log.count('FAIL host acceptance: Actual VST3 F4 did not open its floating browser')==2
checks=int(re.search(r'PASS (\d+) JUCE integration checks',log)[1])
proof=dict(format='gba2.midi-handoff-native-validation',runtimeCommit='35643f6052864d183a1537d0345f0f2365f67c4a',
           initialBuildRun=52425154962,initialWindowsPassed=16,initialWindowsFailures='Two native host F4-input harness failures; other suites passed.',
           juceIntegrationChecks=checks,vst3Sha256=hashlib.sha256(vst.read_bytes()).hexdigest(),
           standaloneSha256=hashlib.sha256(exe.read_bytes()).hexdigest(),harnessCommit=os.environ.get('GITHUB_SHA','local'),
           nativeCartridgeHostPassed=False,flFilenameHostPassed=False,actualFlStudioTested=False)
if '--hosted' in sys.argv:
    for file,field in [('midi-handoff-host.txt','nativeCartridgeHostPassed'),('midi-handoff-fl-filename.txt','flFilenameHostPassed')]:
        text=(root/'build/validation-logs'/file).read_text(errors='replace')
        assert 'actual VST3 host checks' in text and 'PASS native VST3 editor lifecycle' in text and 'FAIL host acceptance' not in text
        proof[field]=True
    proof['windowsSuitesCombined']=18
    proof['note']='FL filename host is a JUCE test host, not FL Studio. Original 16 regression suites plus two corrected native-cartridge host tests.'
    output=root/'build/validation-logs/midi-handoff-native.json';output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(json.dumps(proof,indent=2)+'\n')
print(json.dumps(proof,indent=2))
