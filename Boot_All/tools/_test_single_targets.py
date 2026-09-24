# -*- coding: utf-8 -*-
"""Build every per-board single-target project in Boot_All/MDK-ARM with Keil UV4.
This mirrors what the Keil GUI does when you open a board project and press F7.
Each project must contain exactly ONE target (see gen_boot_all_uvprojx.py: UV4
merges all targets' files into the active target for multi-target projects).
"""
import re
import subprocess
import tempfile
import os

ROOT = 'E:/LBS-NEW-AI-SENSORD-BOOT'
UV4 = 'D:/MDK/UV4/UV4.exe'
BOARDS = ['HK32_Color', 'HK32_Motor', 'HK32_SmallMotor', 'HK32_MagneticSensor',
          'STM32_Gray', 'STM32_GrayV2']

def read_text(path):
    try:
        with open(path, encoding='utf-8', errors='replace') as fh:
            return fh.read()
    except OSError as e:
        raise SystemExit('cannot read %s: %s' % (path, e))

def tag(txt, name):
    m = re.search(r'<%s>(.*?)</%s>' % (name, name), txt)
    if not m:
        raise SystemExit('missing <%s> in project file' % name)
    return m.group(1)

failures = []

for name in BOARDS:
    proj = '%s/Boot_All/MDK-ARM/%s.uvprojx' % (ROOT, name)
    txt = read_text(proj)
    outname = tag(txt, 'OutputName')
    outdir = tag(txt, 'OutputDirectory').strip('.\\/').replace('\\', '/')
    ntargets = len(re.findall(r'<Target>', txt))
    log = os.path.join(tempfile.gettempdir(), '_single_%s.log' % name)
    r = subprocess.run([UV4, '-b', proj, '-j0', '-o', log],
                       capture_output=True, timeout=600)
    body = read_text(log).replace('\r', '')
    errs = [l for l in body.split('\n') if 'Error' in l and 'Q0122E' not in l]
    ok = '0 Error' in body and '0 Warning' in body
    binpath = '%s/Boot_All/MDK-ARM/%s/%s.bin' % (ROOT, outdir, outname)
    hasbin = os.path.exists(binpath)
    if not ok or ntargets != 1 or not hasbin:
        failures.append(name)
    print('%-20s targets=%d exit=%d compiled=%d %s bin=%s %s' % (
        name, ntargets, r.returncode,
        len(re.findall(r'^(?:compiling|assembling) ', body, re.M)),
        'OK' if ok else 'ERRORS',
        'yes' if hasbin else 'MISSING',
        binpath))
    for e in errs[:6]:
        print('     ', e.strip()[:150])

print('\n%d/%d projects built cleanly%s' % (
    len(BOARDS) - len(failures), len(BOARDS),
    '' if not failures else '  FAILED: ' + ', '.join(failures)))
