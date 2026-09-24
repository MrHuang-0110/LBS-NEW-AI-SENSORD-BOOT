# -*- coding: utf-8 -*-
"""
One-time generator for Boot_All/MDK-ARM/<Board>.uvprojx (one SINGLE-target
project per board - see the note at the bottom of this file).
Builds 6 Keil targets from the existing per-board projects:
  HK32 family (from DEV_Boot_Motor/Project/Project.uvprojx):
      HK32_Color / HK32_Motor / HK32_SmallMotor / HK32_MagneticSensor
  STM32G0 family (from DEV_Boot_Gray/MDK-ARM/hal_template.uvprojx):
      STM32_Gray / STM32_GrayV2
Re-run after adding/removing boards or files.
"""
import re

ROOT = 'E:/LBS-NEW-AI-SENSORD-BOOT'

def read(p):
    try:
        with open(ROOT + '/' + p, encoding='utf-8', errors='replace') as fh:
            return fh.read()
    except OSError as e:
        raise SystemExit('cannot read %s: %s' % (p, e))

def find_one(pattern, txt, what):
    m = re.search(pattern, txt, re.S)
    if not m:
        raise SystemExit('pattern not found: %s' % what)
    return m.group(0)

MOTOR = read('DEV_Boot_Motor/Project/Project.uvprojx')
GRAY  = read('DEV_Boot_Gray/MDK-ARM/hal_template.uvprojx')

m_tpl = find_one(r'<Target>.*?</Target>', MOTOR, 'HK32 <Target> block')
g_tpl = find_one(r'<Target>.*?</Target>', GRAY,  'G0 <Target> block')

header = MOTOR[:MOTOR.find('<Targets>')]
footer = MOTOR[MOTOR.find('</Targets>') + len('</Targets>'):]
# use the richer G0 RTE metadata block (drop per-target targetInfo name)
g_rte = GRAY[GRAY.find('<RTE>'):GRAY.find('</RTE>') + 6]
g_rte = re.sub(r'<targetInfos>.*?</targetInfos>', '', g_rte, flags=re.S)
footer = re.sub(r'<RTE>.*?</RTE>', lambda m: g_rte, footer, flags=re.S)

# ---------------- shared include paths ----------------
INC_HK32 = r'..\Core;..\Board;..\HK32\Lib\inc;..\HK32\CMSIS\CM0\Core;..\HK32\CMSIS\CM0;..\HK32\CMSIS\HK32F030M\Include;..\HK32\CMSIS\HK32F030M\Source'
INC_G0   = r'..\Core;..\Board;..\STM32G0\Inc;..\STM32G0\Drivers\STM32G0xx_HAL_Driver\Inc;..\STM32G0\Drivers\STM32G0xx_HAL_Driver\Inc\Legacy;..\STM32G0\Drivers\CMSIS\Device\ST\STM32G0xx\Include;..\STM32G0\Drivers\CMSIS\Include'

FROMELF = r'D:\MDK\ARM\ARMCLANG\bin\fromelf.exe --bin -o .\{outdir}\{name}.bin .\{outdir}\{name}.axf'

# ---------------- file groups ----------------
def fe(fname, ftype, path):
    return '        <File>\n          <FileName>%s</FileName>\n          <FileType>%d</FileType>\n          <FilePath>%s</FilePath>\n        </File>\n' % (fname, ftype, path)

def group(gname, entries):
    s = '      <Group>\n        <GroupName>%s</GroupName>\n        <Files>\n' % gname
    for fname, ftype, path in entries:
        s += fe(fname, ftype, path)
    s += '        </Files>\n      </Group>\n'
    return s

CORE_C = [('boot_main.c', 1, r'..\Core\boot_main.c'),
          ('LB_Queue.c', 1, r'..\Core\LB_Queue.c'),
          ('LB_AnalysisProtocol.c', 1, r'..\Core\LB_AnalysisProtocol.c')]

GROUPS_HK32 = (
    group('Core', CORE_C) +
    group('Board',
        [('board_hk32.c', 1, r'..\Board\board_hk32.c'),
         ('hk32_usart.c', 1, r'..\Board\hk32_usart.c'),
         ('hk32_flash.c', 1, r'..\Board\hk32_flash.c'),
         ('hk32_delay.c', 1, r'..\Board\hk32_delay.c'),
         ('hk32_it.c',    1, r'..\Board\hk32_it.c')]) +
    group('StdPeriph_Driver',
        [('hk32f030m_rcc.c', 1, r'..\HK32\Lib\src\hk32f030m_rcc.c'),
         ('hk32f030m_gpio.c', 1, r'..\HK32\Lib\src\hk32f030m_gpio.c'),
         ('hk32f030m_usart.c', 1, r'..\HK32\Lib\src\hk32f030m_usart.c'),
         ('hk32f030m_misc.c', 1, r'..\HK32\Lib\src\hk32f030m_misc.c'),
         ('hk32f030m_syscfg.c', 1, r'..\HK32\Lib\src\hk32f030m_syscfg.c'),
         ('hk32f030m_exti.c', 1, r'..\HK32\Lib\src\hk32f030m_exti.c'),
         ('hk32f030m_flash.c', 1, r'..\HK32\Lib\src\hk32f030m_flash.c')]) +
    group('CMSIS',
        [('system_hk32f030m.c', 1, r'..\HK32\CMSIS\HK32F030M\Source\system_hk32f030m.c')]) +
    group('Startup',
        [('KEIL_Startup_hk32f030m.s', 2, r'..\HK32\CMSIS\HK32F030M\Source\KEIL_Startup_hk32f030m.s')])
)

HAL_SRC = [
 'stm32g0xx_hal_gpio.c','stm32g0xx_hal_adc.c','stm32g0xx_hal_adc_ex.c','stm32g0xx_ll_adc.c',
 'stm32g0xx_hal_rcc.c','stm32g0xx_hal_rcc_ex.c','stm32g0xx_ll_rcc.c','stm32g0xx_hal_flash.c',
 'stm32g0xx_hal_flash_ex.c','stm32g0xx_hal_dma.c','stm32g0xx_hal_dma_ex.c','stm32g0xx_hal_pwr.c',
 'stm32g0xx_hal_pwr_ex.c','stm32g0xx_hal_cortex.c','stm32g0xx_hal.c','stm32g0xx_hal_exti.c',
 'stm32g0xx_hal_tim.c','stm32g0xx_hal_tim_ex.c','stm32g0xx_hal_uart.c','stm32g0xx_hal_uart_ex.c']

GROUPS_G0 = (
    group('Core', CORE_C) +
    group('Board',
        [('board_stm32g0.c', 1, r'..\Board\board_stm32g0.c'),
         ('stm32g0_usart.c', 1, r'..\Board\stm32g0_usart.c'),
         ('stm32g0_flash.c', 1, r'..\Board\stm32g0_flash.c')]) +
    group('Application/User',
        [('gpio.c', 1, r'..\STM32G0\Src\gpio.c'),
         ('tim.c', 1, r'..\STM32G0\Src\tim.c'),
         ('adc.c', 1, r'..\STM32G0\Src\adc.c'),
         ('stm32g0xx_it.c', 1, r'..\STM32G0\Src\stm32g0xx_it.c'),
         ('stm32g0xx_hal_msp.c', 1, r'..\STM32G0\Src\stm32g0xx_hal_msp.c')]) +
    group('Drivers/CMSIS',
        [('system_stm32g0xx.c', 1, r'..\STM32G0\Drivers\CMSIS\Device\ST\STM32G0xx\Source\Templates\system_stm32g0xx.c')]) +
    group('Drivers/STM32G0xx_HAL_Driver',
        [(f, 1, r'..\STM32G0\Drivers\STM32G0xx_HAL_Driver\Src\%s' % f) for f in HAL_SRC]) +
    group('Startup',
        [('startup_stm32g030xx.s', 2, r'..\STM32G0\startup_stm32g030xx.s')])
)

# ---------------- target builder ----------------
# Each board gets its OWN output directory (e.g. .\Objects_STM32_Gray\) so that
# incremental builds of different boards never reuse/overwrite each other's .o
# files (verified: with a shared .\Objects\, building Gray then GrayV2 could
# link the wrong stm32g0_usart.o into the second board's firmware).
def build_target(tpl, name, outname, define, incpath, groups, device=None):
    t = tpl
    outdir = 'Objects_' + name
    t = re.sub(r'<TargetName>.*?</TargetName>', '<TargetName>%s</TargetName>' % name, t, count=1)
    t = re.sub(r'<OutputName>.*?</OutputName>', '<OutputName>%s</OutputName>' % outname, t, count=1)
    t = re.sub(r'<OutputDirectory>.*?</OutputDirectory>', lambda m: '<OutputDirectory>.\\%s\\</OutputDirectory>' % outdir, t, count=1)
    t = re.sub(r'<Define>.*?</Define>', '<Define>%s</Define>' % define, t)
    t = re.sub(r'<IncludePath>.*?</IncludePath>', lambda m: '<IncludePath>%s</IncludePath>' % incpath, t)
    if device:
        t = re.sub(r'<Device>.*?</Device>', '<Device>%s</Device>' % device, t, count=1)
        t = re.sub(r'\$\$Device:[^$]*\$', '$$Device:%s$' % device, t)
    t = re.sub(r'<Groups>.*?</Groups>', lambda m: '<Groups>\n' + groups + '    </Groups>', t, flags=re.S)
    # enable the fromelf --bin conversion only in the AFTER-BUILD block
    am = re.search(r'<AfterMake>.*?</AfterMake>', t, re.S)
    if am:
        am_new = re.sub(r'<RunUserProg1>\d+</RunUserProg1>', '<RunUserProg1>1</RunUserProg1>', am.group(0), count=1)
        am_new = re.sub(r'<UserProg1Name>.*?</UserProg1Name>',
                        lambda m: '<UserProg1Name>%s</UserProg1Name>' % FROMELF.format(name=outname, outdir=outdir),
                        am_new, count=1)
        t = t.replace(am.group(0), am_new)
    return t

HK32_TARGETS = [
    ('HK32_Color',          'Boot_Color',          'HK32F030M,HK32F030MF4P6,BOARD_COLOR',           None),
    ('HK32_Motor',          'Boot_Motor',          'HK32F030M,HK32F030MF4P6,BOARD_MOTOR',           None),
    ('HK32_SmallMotor',     'Boot_SmallMotor',     'HK32F030M,HK32F030MF4P6,BOARD_SMALLMOTOR',      None),
    ('HK32_MagneticSensor', 'Boot_MagneticSensor', 'HK32F030M,HK32F030MF4P6,BOARD_MAGNETIC_SENSOR', None),
]
G0_TARGETS = [
    # device: Gray (V1) = STM32G030F6Px (TSSOP20); GrayV2 (V2) = STM32G030K6Tx (LQFP32)
    ('STM32_Gray',   'Boot_Gray',   'USE_HAL_DRIVER,STM32G030xx,BOARD_GRAY',   'STM32G030F6Px'),
    ('STM32_GrayV2', 'Boot_GrayV2', 'USE_HAL_DRIVER,STM32G030xx,BOARD_GRAYV2', 'STM32G030K6Tx'),
]

hk = [build_target(m_tpl, name, outname, define, INC_HK32, GROUPS_HK32, device) for name, outname, define, device in HK32_TARGETS]
g0 = [build_target(g_tpl, name, outname, define, INC_G0, GROUPS_G0, device) for name, outname, define, device in G0_TARGETS]

# UV4's parser is indentation sensitive between targets (as written by Keil):
# indent every line of each target block by 4 spaces, targets separated by a blank line
def indent_block(block):
    out = []
    for line in block.split('\n'):
        out.append('    ' + line if line.strip() else line)
    return '\n'.join(out)

targets = '\n\n'.join(indent_block(t) for t in hk + g0)

# ---- UV4 (GUI Rebuild AND CLI -b) merges ALL targets' files into the active
# ---- target for ANY multi-target project (verified with official Keil
# ---- projects). The multi-target file is therefore unusable and NOT emitted.
# ---- Only per-board SINGLE-TARGET projects are generated.
def write_project(path, target_blocks):
    content = header + '<Targets>\n' + '\n\n'.join(indent_block(t) for t in target_blocks) + '\n  </Targets>\n' + footer
    try:
        with open(path, 'w', encoding='utf-8', newline='') as fh:
            fh.write(content)
    except OSError as e:
        raise SystemExit('cannot write %s: %s' % (path, e))

for t, (name, outname, define, device) in zip(hk, HK32_TARGETS):
    write_project('%s/Boot_All/MDK-ARM/%s.uvprojx' % (ROOT, name), [t])
for t, (name, outname, define, device) in zip(g0, G0_TARGETS):
    write_project('%s/Boot_All/MDK-ARM/%s.uvprojx' % (ROOT, name), [t])
print('written single-target projects:', [n for n, _, _, _ in HK32_TARGETS] + [n for n, _, _, _ in G0_TARGETS])
