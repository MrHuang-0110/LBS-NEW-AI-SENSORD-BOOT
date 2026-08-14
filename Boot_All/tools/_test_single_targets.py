# -*- coding: utf-8 -*-
"""Extract each target of Boot_All into a single-target project and build it.
This mirrors what Keil GUI does when you select a target and press F7."""
import re
import subprocess
import os

ROOT = 'E:/LBS-NEW-AI-SENSORD-BOOT'
SRC = ROOT + '/Boot_All/MDK-ARM/Boot_All.uvprojx'
UV4 = 'D:/MDK/UV4/UV4.exe'

txt = open(SRC, encoding='utf-8').read()
targets = re.findall(r'<Target>.*?</Target>', txt, re.S)
print('targets found:', len(targets))

header = txt[:txt.find('<Targets>')]
footer = txt[txt.find('</Targets>') + len('</Targets>'):]

for i, t in enumerate(targets):
    name = re.search(r'<TargetName>(.*?)</TargetName>', t).group(1)
    outfile = '%s/Boot_All/MDK-ARM/_single_%s.uvprojx' % (ROOT, name)
    content = header + '<Targets>\n    ' + t + '\n  </Targets>\n' + footer
    open(outfile, 'w', encoding='utf-8', newline='').write(content)
    log = '%s/Boot_All/MDK-ARM/_single_%s.log' % (ROOT, name)
    r = subprocess.run([UV4, '-b', outfile, '-j0', '-o', log],
                       capture_output=True, timeout=600)
    body = open(log, encoding='utf-8', errors='replace').read().replace('\r', '')
    errs = [l for l in body.split('\n') if 'Error' in l and 'Q0122E' not in l]
    ok = '0 Error' in body
    print('%-16s exit=%d  compiled=%d  %s' % (
        name, r.returncode,
        len(re.findall(r'^(?:compiling|assembling) ', body, re.M)),
        'OK' if ok else 'ERRORS'))
    for e in errs[:6]:
        print('     ', e.strip()[:150])
